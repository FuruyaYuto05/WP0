#pragma once
#include <d3d12.h>

class DirectXCommon;
class Camera;

// 3Dオブジェクト共通部
class Object3dCommon
{
public:
	void Initialize(DirectXCommon* dxCommon);

	DirectXCommon* GetDxCommon() const { return dxCommon_; }

	void SetCommonDrawSetting();

	// ==============================
	// デフォルトカメラを設定する
	// ==============================
	void SetDefaultCamera(Camera* camera) { this->defaultCamera_ = camera; }

	// ==============================
	// デフォルトカメラを取得する
	// ==============================
	Camera* GetDefaultCamera() const { return defaultCamera_; }

	ID3D12PipelineState* graphicsPipelineState_ = nullptr;
	ID3D12PipelineState* graphicsPipelineStateSkybox_ = nullptr;

	ID3D12PipelineState* GetGraphicsPipelineStateSkybox() const {
		return graphicsPipelineStateSkybox_;
	}

	static Object3dCommon* GetInstance();

private:
	void CreateRootSignature();
	void CreateGraphicsPipeline();

private:
	DirectXCommon* dxCommon_ = nullptr;

	// ==============================
	// 3Dオブジェクトが共通で使うデフォルトカメラ
	// ==============================
	Camera* defaultCamera_ = nullptr;

	ID3D12RootSignature* rootSignature_ = nullptr;
};