#pragma once

#include "BaseScene.h"

class Input;

// シーンの所有・管理を担当するクラス
class SceneManager {
public:
	static SceneManager* GetInstance();

	// 次のシーンを予約する
	void SetNextScene(BaseScene* nextScene) { nextScene_ = nextScene; }
	void SetInput(Input* input) { input_ = input; }
	void Update();
	void Draw();
	void Finalize();

private:
	SceneManager() = default;
	~SceneManager();
	SceneManager(const SceneManager&) = delete;
	SceneManager& operator=(const SceneManager&) = delete;

	// 今のシーン（実行中のシーン）
	BaseScene* scene_ = nullptr;
	// 次のシーン（予約中のシーン）
	BaseScene* nextScene_ = nullptr;
	Input* input_ = nullptr;
};
