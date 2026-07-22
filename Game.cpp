#include "Game.h"
#include "Camera.h"
#include "ParticleEmitter.h"
#include "ParticleManager.h"
#include "Object3d.h"
#include "Object3dCommon.h"
#include "Model.h"
#include "ModelManager.h"
#include "Sprite.h"
#include "SpriteCommon.h"
#include "TextureManager.h"
#include "ImGuiManager.h"
#include "SrvManager.h"
#include "DirectXCommon.h"
#include <cmath>
#include <string>
#include <imgui.h>
void Game::Initialize() {
	Framework::Initialize(); soundData_ = sound_->LoadFile("resources/Alarm01.wav"); sound_->PlayWave(soundData_);
	ParticleManager::GetInstance()->CreateParticleGroup("circle", "resources/effect/circle2.png"); particleEmitter_ = new ParticleEmitter("circle", { 0,0,0 }, 10, 0.5f);
	TextureManager::GetInstance()->LoadTexture("resources/uvChecker.png"); TextureManager::GetInstance()->LoadTexture("monsterBall.png");
	camera_ = new Camera(); camera_->SetRotate({ 0.3f,0,0 }); camera_->SetTranslate({ 0,4,-10 }); object3dCommon_->SetDefaultCamera(camera_);
	for (uint32_t i = 0; i < 5; ++i) { Sprite* s = new Sprite(); s->Initialize(spriteCommon_, i % 2 ? "monsterBall.png" : "resources/uvChecker.png"); s->SetPosition({ 100.0f + 150.0f * i,100.0f }); s->SetSize({ 128,128 }); sprites_.push_back(s); }
	sprite_ = new Sprite(); sprite_->Initialize(spriteCommon_, "resources/uvChecker.png");
	ModelManager::GetInstance()->LoadModel("human/sneakWalk.gltf"); ModelManager::GetInstance()->LoadModel("axis.obj"); animatedModel_ = ModelManager::GetInstance()->FindModel("human/sneakWalk.gltf");
	object3d1_ = new Object3d(); object3d1_->Initialize(object3dCommon_); object3d1_->SetModel("human/sneakWalk.gltf"); object3d1_->SetTranslate({ -2,0,0 }); object3d1_->SetRotate({ 0,3.14f,0 });
	object3d2_ = new Object3d(); object3d2_->Initialize(object3dCommon_); object3d2_->SetModel("axis.obj"); object3d2_->SetTranslate({ 2,0,0 }); animation_ = LoadAnimationFile("resources/human", "sneakWalk.gltf");
}
void Game::Finalize() { delete object3d1_; delete object3d2_; delete sprite_; for (auto s : sprites_) { delete s; } delete particleEmitter_; delete camera_; sound_->Unload(&soundData_); Framework::Finalize(); }
void Game::Update() {
	Framework::Update();
	if (IsEndRequest()) return;

#ifdef USE_IMGUI
	ImGui::Begin("Object3d_2 Settings");
	Math::Vector3 position = object3d2_->GetTranslate();
	if (ImGui::DragFloat3("Position", &position.x, 0.1f)) object3d2_->SetTranslate(position);
	Math::Vector3 rotation = object3d2_->GetRotate();
	if (ImGui::DragFloat3("Rotation", &rotation.x, 0.01f)) object3d2_->SetRotate(rotation);
	Math::Vector3 scale = object3d2_->GetScale();
	if (ImGui::DragFloat3("Scale", &scale.x, 0.01f)) object3d2_->SetScale(scale);
	ImGui::End();
#endif

	if (animatedModel_ && animation_.duration > 0) { animationTime_ = std::fmod(animationTime_ + 1.0f / 60.0f, animation_.duration); animatedModel_->UpdateSkeleton(animation_, animationTime_); }
	camera_->Update(); ParticleManager::GetInstance()->Update(camera_->GetViewProjectionMatrix()); particleEmitter_->Update(); object3d1_->Update(); object3d2_->Update(); sprite_->Update(); for (auto s : sprites_) { s->Update(); } imguiManager_->End();
}
void Game::Draw() { dxCommon_->PreDraw(); object3dCommon_->SetCommonDrawSetting(); srvManager_->PreDraw(); object3d2_->Draw(); srvManager_->PreDraw(); ParticleManager::GetInstance()->Draw(); imguiManager_->Draw(); dxCommon_->PostDraw(); }
