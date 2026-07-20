#define DIRECTINPUT_VERSION     0x0800
#include <dinput.h>

#include "Input.h"

#include <Windows.h>
#include <cstdint>
#include <string>
#include <format>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <cassert>
#include <dxgidebug.h>
#include <dxcapi.h>
#include <fstream>
#include <sstream>
#include <random>
#include <cmath>

#include "externals/imgui/imgui.h"
#include "externals/imgui/imgui_impl_dx12.h"
#include "externals/imgui/imgui_impl_win32.h"
#include "externals/DirectXTex/DirectXTex.h"

#include "WinApp.h"
#include "DirectXCommon.h"
#include <wrl.h>
#include "SpriteCommon.h"
#include "Sprite.h"
#include "Math.h"
#include "TextureManager.h"
#include "Object3dCommon.h"
#include "Object3d.h"
#include "ModelManager.h"
#include "Skybox.h"
#include "Animation.h"
#include "Model.h"
#include "Camera.h"
#include "SrvManager.h"
#include "ParticleManager.h"
#include "ParticleEmitter.h"

using namespace Microsoft::WRL;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);


#pragma comment(lib,"dxcompiler.lib")
#pragma comment(lib,"dxguid.lib")
#pragma comment(lib,"d3d12.lib")
#pragma comment(lib,"dxgi.lib")
#pragma comment(lib,"dinput8.lib")
#pragma comment(lib,"dxguid.lib")

//ウィンドウプロシージャ
LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg,
	WPARAM wparam, LPARAM lparam) {
	if (ImGui_ImplWin32_WndProcHandler(hwnd, msg, wparam, lparam)) {
		return true;
	}

	//メッセージに応じてゲーム固有の処理を行う
	switch (msg) {
		//ウィンドウが破棄された
	case WM_DESTROY:
		//OSに対して、アプリの終了を伝える
		PostQuitMessage(0);
		return 0;
	}

	//標準のメッセージ処理を行う
	return DefWindowProc(hwnd, msg, wparam, lparam);
}

void Log(const std::string& message) {
	OutputDebugStringA(message.c_str());
}

std::wstring ConvertString(const std::string& str) {
	if (str.empty()) {
		return std::wstring();
	}

	auto sizeNeeded = MultiByteToWideChar(CP_UTF8, 0, reinterpret_cast<const char*>(&str[0]), static_cast<int>(str.size()), NULL, 0
	);
	if (sizeNeeded == 0) {
		return std::wstring();
	}
	std::wstring result(sizeNeeded, 0);
	MultiByteToWideChar(CP_UTF8, 0, reinterpret_cast<const char*>(&str[0]), static_cast<int>(str.size()), &result[0], sizeNeeded);
	return result;
}

std::string ConverString(const std::wstring& str) {
	if (str.empty()) {
		return std::string();
	}


	auto sizeNeeded = WideCharToMultiByte(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), NULL, 0, NULL, NULL);
	if (sizeNeeded == 0) {
		return std::string();
	}
	std::string result(sizeNeeded, 0);
	WideCharToMultiByte(CP_UTF8, 0, str.data(), static_cast<int>(str.size()), result.data(), sizeNeeded, NULL, NULL);
	return result;
}

IDxcBlob* CompileShader(
	const std::wstring& filePath,
	const wchar_t* profile,
	IDxcUtils* dxcUtils,
	IDxcCompiler3* dxcCompiler,
	IDxcIncludeHandler* includeHandler
)

{
	Log(ConverString(std::format(L"Begin CompliteShader,path:{},profile:{}\n", filePath, profile)));
	IDxcBlobEncoding* shaderSource = nullptr;
	HRESULT hr = dxcUtils->LoadFile(filePath.c_str(), nullptr, &shaderSource);
	assert(SUCCEEDED(hr));
	DxcBuffer shaderSourceBuffer;
	shaderSourceBuffer.Ptr = shaderSource->GetBufferPointer();
	shaderSourceBuffer.Size = shaderSource->GetBufferSize();
	shaderSourceBuffer.Encoding = DXC_CP_UTF8;

	LPCWSTR arguments[] = {
		filePath.c_str(),
		L"-E",L"main",
		L"-T",profile,
		L"-Zi",L"-Qembed_debug",
		L"-Od",
		L"-Zpr",
	};
	IDxcResult* shaderResult = nullptr;
	hr = dxcCompiler->Compile(
		&shaderSourceBuffer,
		arguments,
		_countof(arguments),
		includeHandler,
		IID_PPV_ARGS(&shaderResult)
	);
	assert(SUCCEEDED(hr));

	IDxcBlobUtf8* shaderError = nullptr;
	shaderResult->GetOutput(DXC_OUT_ERRORS, IID_PPV_ARGS(&shaderError), nullptr);
	if (shaderError != nullptr && shaderError->GetStringLength() != 0) {
		Log(shaderError->GetStringPointer());
		assert(false);
	}

	IDxcBlob* shaderBlob = nullptr;
	hr = shaderResult->GetOutput(DXC_OUT_OBJECT, IID_PPV_ARGS(&shaderBlob), nullptr);
	assert(SUCCEEDED(hr));
	Log(ConverString(std::format(L"Compile Succeded, path:{}, profile:{}\n", filePath, profile)));
	shaderSource->Release();
	shaderResult->Release();
	return shaderBlob;

}

DirectX::ScratchImage LoadTexture(const std::string& filePath) {
	DirectX::ScratchImage image{};
	std::wstring filePathW = ConvertString(filePath);
	HRESULT hr = DirectX::LoadFromWICFile(filePathW.c_str(), DirectX::WIC_FLAGS_FORCE_SRGB, nullptr, image);

	DirectX::ScratchImage mipImages{};
	hr = DirectX::GenerateMipMaps(image.GetImages(), image.GetImageCount(), image.GetMetadata(), DirectX::TEX_FILTER_SRGB, 0, mipImages);
	assert(SUCCEEDED(hr));

	return mipImages;
}

ID3D12Resource* CreateTextureResource(ID3D12Device* device, const DirectX::TexMetadata& metadata) {
	D3D12_RESOURCE_DESC resourceDesc{};
	resourceDesc.Width = UINT(metadata.width);
	resourceDesc.Height = UINT(metadata.height);
	resourceDesc.MipLevels = UINT16(metadata.mipLevels);
	resourceDesc.DepthOrArraySize = UINT16(metadata.arraySize);
	resourceDesc.Format = metadata.format;
	resourceDesc.SampleDesc.Count = 1;
	resourceDesc.Dimension = D3D12_RESOURCE_DIMENSION(metadata.dimension);

	D3D12_HEAP_PROPERTIES heapProperties{};
	heapProperties.Type = D3D12_HEAP_TYPE_CUSTOM;
	heapProperties.CPUPageProperty = D3D12_CPU_PAGE_PROPERTY_WRITE_BACK;
	heapProperties.MemoryPoolPreference = D3D12_MEMORY_POOL_L0;

	ID3D12Resource* resource = nullptr;
	HRESULT hr = device->CreateCommittedResource(
		&heapProperties,
		D3D12_HEAP_FLAG_NONE,
		&resourceDesc,
		D3D12_RESOURCE_STATE_GENERIC_READ,
		nullptr,
		IID_PPV_ARGS(&resource));
	assert(SUCCEEDED(hr));
	return resource;
}

void UploadTextureData(ID3D12Resource* texture, const DirectX::ScratchImage& mipImages) {

	const DirectX::TexMetadata& metadata = mipImages.GetMetadata();

	for (size_t mipLevel = 0; mipLevel < metadata.mipLevels; ++mipLevel) {
		const DirectX::Image* img = mipImages.GetImage(mipLevel, 0, 0);
		HRESULT hr = texture->WriteToSubresource(
			UINT(mipLevel),
			nullptr,
			img->pixels,
			UINT(img->rowPitch),
			UINT(img->slicePitch)
		);
		assert(SUCCEEDED(hr));
	}
}




// Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {

	WinApp* winApp = nullptr;

	winApp = new WinApp();
	winApp->Initialize();

	DirectXCommon* dxCommon = nullptr;       

	// ==============================
	// DirectXの初期化
	// ==============================
	dxCommon = new DirectXCommon();
	dxCommon->Initialize(winApp);

	// ==============================
	// SRVマネージャを作成・初期化
	// ==============================
	SrvManager* srvManager = new SrvManager();
	srvManager->Initialize(dxCommon);


	// ==============================
	// ImGuiの初期化
	//IMGUI_CHECKVERSION();
	//ImGui::CreateContext();
	//ImGui::StyleColorsDark();
	//ImGui_ImplWin32_Init(winApp->GetHwnd());
	//ImGui_ImplDX12_Init(
	//	dxCommon->GetDevice(),
	//	1,
	//	DXGI_FORMAT_R8G8B8A8_UNORM,
	//	// 👇あなたのSrvManagerに合わせて変更した部分です
	//	nullptr, // ここはnullptrを渡しても、ImGuiがハンドルから自動でヒープを特定してくれます
	//	srvManager->GetCPUDescriptorHandle(0),
	//	srvManager->GetGPUDescriptorHandle(0)
	//);

	// ==============================
	// TextureManagerを初期化
	// LoadTextureより先に必ず呼ぶ
	// ==============================
	TextureManager::GetInstance()->Initialize(dxCommon, srvManager);

	// ==============================
	// ParticleManagerを初期化
	// ==============================
	ParticleManager::GetInstance()->Initialize(dxCommon, srvManager);

	// ==============================
	// パーティクルグループ作成
	// Emitで "circle" を使う前に必ず作っておく
	// ==============================
	ParticleManager::GetInstance()->CreateParticleGroup(
		"circle",
		"resources/effect/circle2.png"
	);

	// ==============================
	// ParticleEmitter作成
	// ==============================

	ParticleEmitter* particleEmitter = new ParticleEmitter(
		"circle",
		{ 0.0f, 0.0f, 0.0f },
		10,
		0.5f
	);

	// ==============================
	// テクスチャ読み込み
	// Initializeの後に呼ぶ
	// ==============================
	TextureManager::GetInstance()->LoadTexture("resources/uvChecker.png");
	TextureManager::GetInstance()->LoadTexture("monsterBall.png");
	TextureManager::GetInstance()->LoadTexture("resources/rostock_laage_airport_4k.dds");
	SpriteCommon* spriteCommon = nullptr;
	//スプライト共通部の初期化
	spriteCommon = new SpriteCommon;
	spriteCommon->Initialize(dxCommon);


	Object3dCommon* object3dCommon = nullptr;
	// 3Dオブジェクト共通部の初期化
	object3dCommon = new Object3dCommon();
	object3dCommon->Initialize(dxCommon);

	// ==============================
    // 3D用カメラを作成
    // ==============================
	Camera* camera = new Camera();

	// ==============================
	// カメラの初期位置を設定
	// 少し上・後ろから見る
	// ==============================
	camera->SetRotate({ 0.3f, 0.0f, 0.0f });
	camera->SetTranslate({ 0.0f, 4.0f, -10.0f });

	// ==============================
	// Object3dCommonにデフォルトカメラとして登録
	// ==============================
	object3dCommon->SetDefaultCamera(camera);

	Skybox* skybox = new Skybox();

	const std::string kSkyboxTexturePath = "resources/rostock_laage_airport_4k.dds";

	skybox->Initialize(dxCommon, kSkyboxTexturePath); 

	////DXGIファクトリーの作成
	IDXGIFactory7* dxgiFactory = nullptr;
	////HRESULTはWindows刑のエラーコードであり、
	////関数が成功したかどうかSUCCEDEDマクロで判定できる
	HRESULT hr = CreateDXGIFactory(IID_PPV_ARGS(&dxgiFactory));

	ID3D12Device* device = nullptr;

	//ポインタ
	Input* input = nullptr;
	//入力の初期化
	input = new Input();
	input->Initialize(winApp);

	////dxCompilerを初期化
	IDxcUtils* dxcUtils = nullptr;
	IDxcCompiler3* dxcCompiler = nullptr;

	IDxcIncludeHandler* includeHandler = nullptr;

	hr = DxcCreateInstance(CLSID_DxcUtils, IID_PPV_ARGS(&dxcUtils));
	assert(SUCCEEDED(hr));

	hr = DxcCreateInstance(CLSID_DxcCompiler, IID_PPV_ARGS(&dxcCompiler));
	assert(SUCCEEDED(hr));

	hr = dxcUtils->CreateDefaultIncludeHandler(&includeHandler);
	assert(SUCCEEDED(hr));

	

	// 1. まず、使いたい画像のファイル名をリストにします
	std::vector<std::string> texFiles = {
		"resources/uvChecker.png",
		"monsterBall.png", // ← スライドで使っている別の画像のパスに変えてください
		"resources/uvChecker.png",
		"monsterBall.png",
		"resources/uvChecker.png"
	};

	std::vector<Sprite*> sprites;

	for (uint32_t i = 0; i < 5; ++i) {
		Sprite* sprite = new Sprite();

		// 2. ループの番号 (i) に応じて、違うファイル名を取り出して渡します
		// texFiles[i] を使うのがポイントです！
		sprite->Initialize(spriteCommon, texFiles[i]);

		float x_position = 100.0f + 150.0f * i;
		sprite->SetPosition({ x_position, 100.0f });
		sprite->SetSize({ 128.0f, 128.0f }); // 見やすいサイズに設定

		sprites.push_back(sprite);
	}	

	Sprite* sprite = new Sprite();
	// Initialize()に SpriteCommon などの必要な情報を渡す想定
	sprite->Initialize(spriteCommon, "resources/uvChecker.png");
	
	// 1. DirectXCommonの初期化のあと、TextureManagerなどの後が良いです
	ModelManager::GetInstance()->Initialize(dxCommon,srvManager);

	// 2. ここでモデルをロードします（ファイルパスを指定）
	// これにより、ModelManager内の map にモデルデータが保管されます
	ModelManager::GetInstance()->LoadModel("human/sneakWalk.gltf");
	// 他のモデルを使う場合はここに追加します
    ModelManager::GetInstance()->LoadModel("axis.obj");

	Model* animatedCubeModel = ModelManager::GetInstance()->FindModel("human/sneakWalk.gltf");

	//Object3d* object3d = new Object3d();
	//object3d->Initialize(object3dCommon);

	// 1体目のオブジェクト（左側）
	Object3d* object3d_1 = new Object3d();
	object3d_1->Initialize(object3dCommon);
	object3d_1->SetModel("human/sneakWalk.gltf");
	object3d_1->SetTranslate({ -2.0f, 0.0f, 0.0f }); // 少し左にずらす
	object3d_1->SetRotate({ 0.0f, 3.14f, 0.0f });

	// 2体目のオブジェクト（右側）
	Object3d* object3d_2 = new Object3d();
	object3d_2->Initialize(object3dCommon);
	object3d_2->SetModel("axis.obj"); // 同じモデルデータを使い回す！
	object3d_2->SetTranslate({ 2.0f, 0.0f, 0.0f }); // 少し右にずらす
	object3d_2->SetRotate({ 0.0f, 0.0f, 0.0f });

	//deltaTimeの設定
	const float kDeltaTime = 1.0f / 60.0f;

	Animation animation = LoadAnimationFile("resources/human", "sneakWalk.gltf");
	float animationTime = 0.0f;

	//ウィンドウの×ボタンが押されるまでループ
	while (true) {

		// 変更: WinApp::ProcessMessage() にメッセージ処理を任せる
		// ProcessMessage() が true を返したら WM_QUIT が来たということ
		if (winApp->ProcessMessage()) {
			break; // ゲームループを抜ける
		} 
		{
			//入力の更新  <= ❌ 初期化時に一度だけ呼ばれている
			input->Update();

			animationTime += kDeltaTime;
			animationTime = std::fmod(animationTime, animation.duration);


			//if (!animation.nodeAnimations.empty()) {
			//	auto it = animation.nodeAnimations.begin();
			//	NodeAnimation& rootNodeAnimation = it->second;

			//	Math::Vector3 translate = CalculateValue(rootNodeAnimation.translate, animationTime);
			//	Math::Quaternion rotate = CalculateValue(rootNodeAnimation.rotate, animationTime);
			//	Math::Vector3 scale = CalculateValue(rootNodeAnimation.scale, animationTime);

			//	Math::Matrix4x4 localMatrix = Math::MakeAffineMatrix(scale, rotate, translate);

			//	object3d_1->SetLocalMatrix(localMatrix);
			//}

			//object3d->Update();


			// ==============================
            // カメラ行列を更新
            // Object3dより先に更新する
            // ==============================
			camera->Update();

			// ==============================
			// ParticleManager更新
			// ==============================
			ParticleManager::GetInstance()->Update(camera->GetViewProjectionMatrix());

			// ==============================
			// ParticleEmitter更新
			// ==============================
			particleEmitter->Update();

			object3d_1->Update();
			object3d_2->Update();


			if (input->Pushkey(DIK_0)) {
				OutputDebugStringA("Hit 0\n");
			}

			// [NEW] Sprite::Update() を呼び出す
			sprite->Update();

			// スプライトの更新
            // vector の要素を一つずつ取り出す
			for (Sprite* sprite : sprites) {

				// 例: 特定のスプライトのみを動かす、または共通のロジック
				// sprite->SetRotation(sprite->GetRotation() + 0.01f);

				// 座標変換行列の再計算
				sprite->Update();
			}

			ImGui_ImplDX12_NewFrame();
			ImGui_ImplWin32_NewFrame();
			ImGui::NewFrame();

			//開発用UIの処理
			ImGui::ShowDemoWindow();

			ImGui::Begin("Settings");
		
			// 1. 現在の位置を取得
			Math::Vector2 currentPos = sprite->GetPosition();
			Math::Vector3 currentRot = sprite->GetRotation();
			
			Math::Vector2 currentSize = sprite->GetSize();

			// 2. DragFloat2 で編集（ここでは Vector3ではなく Vector2 が適切）
			// ImGui::DragFloat2 を使って位置を編集します。
			if (ImGui::DragFloat2("Position", &currentPos.x, 1.0f))
			{
				// 3. 編集された値を Setter で設定
				sprite->SetPosition(currentPos);
			}


			// --- Rotation (Vector3) ---
			if (ImGui::DragFloat3("Rotation", &currentRot.x, 0.01f)) {
				// [FIX] Vector3 の変数を Setter に渡す
				sprite->SetRotation(currentRot);
			}

			// [NEW] Color の Getter/Setter を使った ImGui ウィジェットを追加
			Math::Vector4 currentColor = sprite->GetColor();

			// DragFloat4 ではなく ColorEdit4 を使うことで、カラーピッカーが表示される
			if (ImGui::ColorEdit4("Color", &currentColor.x, ImGuiColorEditFlags_AlphaPreview)) {
				// 編集された値を Setter で設定
				sprite->SetColor(currentColor);
			}

			if (ImGui::DragFloat2("Size", &currentSize.x, 0.1f, 0.1f, 1000.0f)) // 1.0f 単位で、最小 1.0f までの制限
			{
				sprite->SetSize(currentSize);
			}

			ImGui::Text("--- 3D Object ---");

			// 現在の3Dオブジェクトの位置を取得
			Math::Vector3 planeobjPos = object3d_1->GetTranslate();

			Math::Vector3 axisobjPos = object3d_2->GetTranslate();

			// DragFloat3 を使って、X, Y, Z の3つの値を操作できるようにする
			if (ImGui::DragFloat3("Planeobj Position", &planeobjPos.x, 0.1f)) {
				// 操作されたら、新しい位置をセットし直す
				object3d_1->SetTranslate(planeobjPos);
			}
			// 回転の操作
			Math::Vector3 planeobjRot = object3d_1->GetRotate();
			if (ImGui::DragFloat3("Planeobj Rotation", &planeobjRot.x, 0.01f)) {
				object3d_1->SetRotate(planeobjRot);
			}

			if (ImGui::DragFloat3("axisobj Position", &axisobjPos.x, 0.1f)) {
				// 操作されたら、新しい位置をセットし直す
				object3d_2->SetTranslate(axisobjPos);
			}
			Math::Vector3 axisobjRot = object3d_1->GetRotate();
			if (ImGui::DragFloat3("axisobj Rotation", &axisobjRot.x, 0.01f)) {
				object3d_2->SetRotate(axisobjRot);
			}

			ImGui::Text("--- Camera ---");

			// ==============================
			// カメラの位置をImGuiで操作
			// ==============================
			Math::Vector3 cameraPos = camera->GetTranslate();

			if (ImGui::DragFloat3("Camera Position", &cameraPos.x, 0.1f)) {
				camera->SetTranslate(cameraPos);
			}

			// ==============================
			// カメラの回転をImGuiで操作
			// ==============================
			Math::Vector3 cameraRot = camera->GetRotate();

			if (ImGui::DragFloat3("Camera Rotation", &cameraRot.x, 0.01f)) {
				camera->SetRotate(cameraRot);
			}

			ImGui::End();

			//ImGuiの内部コマンド生成
			ImGui::Render();

			// --- 描画前処理 ---
			dxCommon->PreDraw();

			// ==============================
			// 3Dオブジェクト描画
			// ==============================
			object3dCommon->SetCommonDrawSetting();
			srvManager->PreDraw();

			// object3d_1->Draw();
			// object3d_2->Draw();

			// ==============================/
			// Particle描画
			// ==============================
			srvManager->PreDraw();
			ParticleManager::GetInstance()->Draw();

			//object3d->Draw();

	
			
			//dxCommon->GetCommandList()->SetPipelineState(object3dCommon->GetGraphicsPipelineStateSkybox());

			// 2. 立方体の描画コマンドを呼び出す
			//skybox->Draw(dxCommon->GetCommandList());

			// Todo: 全てのObject3d個々の描画


			// --------------------------------------------------------------------------------------
			// 【スプライト描画の準備】
			// --------------------------------------------------------------------------------------
			// スプライト描画の共通設定を積む
			//spriteCommon->SetCommonDrawSettings(dxCommon->GetCommandList());

			// [NEW] Sprite::Draw() を呼び出し、個別の描画コマンドを積む
			//sprite->Draw(dxCommon->GetCommandList());
			//for (Sprite* sprite : sprites) {
			//	sprite->Draw(dxCommon->GetCommandList());
			//}


			ID3D12GraphicsCommandList* commandList = dxCommon->GetCommandList();

			


			ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), dxCommon->GetCommandList());

			dxCommon->PostDraw();
		}

	}

	//変数から型を推測する

	Log(ConverString(std::format(L"WSTRING{}\n", L"abc")));



	//出力ウィンドウへの文字出力
	OutputDebugStringA("Hello,DirectX!\n");

	//delete object3d;

	delete object3d_1;
	delete object3d_2;

	delete sprite;

	delete input;

	ImGui_ImplDX12_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();

	// スプライトの解放
	for (Sprite* sprite : sprites) {
		if (sprite) {
			delete sprite; // newしたオブジェクトを解放
		}
	}

	// ==============================
	// ParticleEmitter解放
	// ==============================
	delete particleEmitter;

	// ==============================
	// Manager系の終了処理
	// ==============================
	ParticleManager::GetInstance()->Finalize();
	TextureManager::GetInstance()->Finalize();
	ModelManager::GetInstance()->Finalize();

	// ==============================
	// 共通クラスの解放
	// ==============================
	delete object3dCommon;
	delete camera;
	delete srvManager;

	// ==============================
	// Windows終了処理
	// ==============================
	winApp->Finalize();

	delete dxCommon;
	delete winApp;
	winApp = nullptr;

	
	return 0;
}
