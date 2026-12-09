#include "map.h"
#include <Novice.h>
#include "ScreenShake.h"
#include <algorithm>
#include <cmath>

namespace {
	// タイル種別：0 = 通行可, 1 = 壁, 2 = 弱点配置タイル, 3 = 次マップ進行タイル

	// チュートリアル ステージ1：基本移動と障害物回避の練習（'3' に触れるか撃つとステージ2へ）
	const int kTutorialMap1[kMapHeight][kMapWidth] = {
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,1,1,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,1,1,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,1,1,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,1,1,0,0,0,1,1,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,1,1,0,0,0,1,1,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,1,1,0,0,0,1,1,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,1,1,0,0,3,0,0,0,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 }
	};

	// チュートリアル ステージ2：壁越しの立ち回り練習（'3' に触れるか撃つと本編へ）
	const int kTutorialMap2[kMapHeight][kMapWidth] = {
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,0,0,0,0,0,3,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,0,0,0,0,3,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,3,0,0,0,0,0,3,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 }
	};

	// 通常フェーズ 0（100%〜75%超）
	const int kPhase0Map[kMapHeight][kMapWidth] = {
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 }
	};

	// 通常フェーズ 1（75%以下〜50%超）
	const int kPhase1Map[kMapHeight][kMapWidth] = {
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,1,1,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,1,1,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 }
	};

	// 通常フェーズ 2（50%以下〜25%超）
	const int kPhase2Map[kMapHeight][kMapWidth] = {
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,1,1,1,1,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 }
	};

	// 通常フェーズ 3（25%以下）
	const int kPhase3Map[kMapHeight][kMapWidth] = {
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,0,0,0,0,0,0,0,0,1 },
		{ 1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,1,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,1 },
		{ 1,1,1,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,1 },
		{ 1,1,1,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 }
	};

	// 弱点出現専用マップ 1（HP 75% 弱点用：'2' の位置に弱点を配置）
	const int kWeak75Map[kMapHeight][kMapWidth] = {
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,1,1,2,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 }
	};

	// 弱点出現専用マップ 2（HP 50% 弱点用：'2' の位置に弱点を配置）
	const int kWeak50Map[kMapHeight][kMapWidth] = {
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,1 },
		{ 1,2,0,0,0,0,0,1,1,0,0,0,0,0,0,0,0,0,1,1,2,0,0,0,0,0,0,0,0,1 },
		{ 1,1,1,1,1,0,0,1,1,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,0,0,0,0,1 },
		{ 1,1,1,1,1,0,0,1,1,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,2,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 }
	};

	// 弱点出現専用マップ 3（HP 25% 弱点用：'2' の位置に弱点を配置）
	const int kWeak25Map[kMapHeight][kMapWidth] = {
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,2,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,2,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,1,1,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,2,0,0,0,0,0,0,1 },
		{ 1,0,0,0,1,1,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,1,1,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,1,1,0,0,2,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 }
	};

	const int (*GetTutorialLayoutByStage(int stage))[kMapWidth] {
		switch (stage) {
		case 2:  return kTutorialMap2;
		case 1:
		default: return kTutorialMap1;
		}
	}

	const int (*GetNormalLayoutByPhase(int phase))[kMapWidth] {
		switch (phase) {
		case 1:  return kPhase1Map;
		case 2:  return kPhase2Map;
		case 3:  return kPhase3Map;
		case 0:
		default: return kPhase0Map;
		}
	}

	const int (*GetWeaknessLayoutByPhase(int weakPhase))[kMapWidth] {
		switch (weakPhase) {
		case 1:  return kWeak75Map;
		case 2:  return kWeak50Map;
		case 3:  return kWeak25Map;
		default: return kPhase0Map;
		}
	}

	void CopyLayout(int dst[kMapHeight][kMapWidth], const int (*src)[kMapWidth]) {
		for (int r = 0; r < kMapHeight; ++r) {
			for (int c = 0; c < kMapWidth; ++c) {
				int v = src[r][c];
				dst[r][c] = (v == 1 || v == 2 || v == 3) ? v : 0;
			}
		}
	}
}

void Map::Initialize() {

	currentPhase_ = 0;
	isWeaknessMap_ = false;
	isTutorialMap_ = false;
	tutorialStage_ = 0;
	shiftCount_ = 0;
	CopyLayout(tiles_, kPhase0Map);

	// 壁の背景画像
	if (backgroundTexture_ < 0) {
		backgroundTexture_ = Novice::LoadTexture(
			"./NoviceResources/Resources/MapBackGround.png"
		);
	}

	// 床の背景画像
	if (floorTexture_ < 0) {
		floorTexture_ = Novice::LoadTexture(
			"./NoviceResources/Resources/MapFloor.png"
		);
	}

	// 通常フェーズの壁画像
	if (phaseWallTextures_[0] < 0) {
		phaseWallTextures_[0] = Novice::LoadTexture(
			"./NoviceResources/Resources/MapPhase0.png");

		phaseWallTextures_[1] = Novice::LoadTexture(
			"./NoviceResources/Resources/MapPhase1.png");

		phaseWallTextures_[2] = Novice::LoadTexture(
			"./NoviceResources/Resources/MapPhase2.png");

		phaseWallTextures_[3] = Novice::LoadTexture(
			"./NoviceResources/Resources/MapPhase3.png");
	}

	// 弱点出現フェーズの壁画像
	if (weakWallTextures_[0] < 0) {
		weakWallTextures_[0] = Novice::LoadTexture(
			"./NoviceResources/Resources/MapWeak1.png");

		weakWallTextures_[1] = Novice::LoadTexture(
			"./NoviceResources/Resources/MapWeak2.png");

		weakWallTextures_[2] = Novice::LoadTexture(
			"./NoviceResources/Resources/MapWeak3.png");
	}

	// チュートリアル用の壁画像
	if (tutorialWallTextures_[0] < 0) {

		tutorialWallTextures_[0] = Novice::LoadTexture(
			"./NoviceResources/Resources/TutorialWall1.png");

		tutorialWallTextures_[1] = Novice::LoadTexture(
			"./NoviceResources/Resources/TutorialWall2.png");
	}
}

void Map::SetTutorialMap(int tutorialStage) {
	int clampedStage = (std::max)(1, (std::min)(2, tutorialStage));
	CopyLayout(tiles_, GetTutorialLayoutByStage(clampedStage));
	currentPhase_ = 0;
	isWeaknessMap_ = false;
	isTutorialMap_ = true;
	tutorialStage_ = clampedStage;
	shiftCount_++;
}

void Map::SetPhaseMap(int phase) {
	int clampedPhase = (std::max)(0, (std::min)(3, phase));
	CopyLayout(tiles_, GetNormalLayoutByPhase(clampedPhase));
	currentPhase_ = clampedPhase;
	isWeaknessMap_ = false;
	isTutorialMap_ = false;
	tutorialStage_ = 0;
	shiftCount_++;
}

void Map::SetWeaknessMap(int weakPhase) {
	int clampedWeak = (std::max)(1, (std::min)(3, weakPhase));
	CopyLayout(tiles_, GetWeaknessLayoutByPhase(clampedWeak));
	currentPhase_ = clampedWeak;
	isWeaknessMap_ = true;
	isTutorialMap_ = false;
	tutorialStage_ = 0;
	shiftCount_++;
}

void Map::Update() {
}

void Map::Draw() const {

	// ==========================================
	// 背景（奥）
	// ==========================================
	ScreenShake::DrawSprite(
		0, 0,
		backgroundTexture_,
		1.0f, 1.0f,
		0.0f,
		WHITE
	);

	// ==========================================
	// マップごとの壁画像を選択
	// ==========================================
	int wallTexture = -1;

	if (isTutorialMap_) {

		// チュートリアルステージ1・2
		wallTexture =
			tutorialWallTextures_[tutorialStage_ - 1];
	}
	else if (isWeaknessMap_) {

		// 弱点出現フェーズ
		wallTexture =
			weakWallTextures_[currentPhase_ - 1];
	}
	else {

		// 通常フェーズ
		wallTexture =
			phaseWallTextures_[currentPhase_];
	}

	// ==========================================
	// 壁画像の描画
	// ==========================================
	if (wallTexture >= 0) {

		ScreenShake::DrawSprite(
			0, 0,
			wallTexture,
			1.0f, 1.0f,
			0.0f,
			WHITE
		);
	}

	// ==========================================
	// 床の背景（手前）
	// ==========================================
	ScreenShake::DrawSprite(
		0, 0,
		floorTexture_,
		1.0f, 1.0f,
		0.0f,
		WHITE
	);
}

bool Map::IsSolid(int col, int row) const {
	if (col < 0 || col >= kMapWidth || row < 0 || row >= kMapHeight) {
		return true;
	}
	return tiles_[row][col] == 1;
}

bool Map::IsWeaknessTile(int col, int row) const {
	if (col < 0 || col >= kMapWidth || row < 0 || row >= kMapHeight) {
		return false;
	}
	return tiles_[row][col] == 2;
}

bool Map::IsNextMapTile(int col, int row) const {
	if (col < 0 || col >= kMapWidth || row < 0 || row >= kMapHeight) {
		return false;
	}
	return tiles_[row][col] == 3;
}

bool Map::IsSolidWorld(float x, float y) const {
	if (kMapChipSize <= 0) {
		return false;
	}
	int col = static_cast<int>(std::floor(x / static_cast<float>(kMapChipSize)));
	int row = static_cast<int>(std::floor(y / static_cast<float>(kMapChipSize)));
	return IsSolid(col, row);
}

bool Map::IsNextMapTileWorld(float x, float y) const {
	if (kMapChipSize <= 0) {
		return false;
	}
	int col = static_cast<int>(std::floor(x / static_cast<float>(kMapChipSize)));
	int row = static_cast<int>(std::floor(y / static_cast<float>(kMapChipSize)));
	return IsNextMapTile(col, row);
}

int Map::FindAllWeaknessTileWorldPos(float outX[], float outY[], int maxCount) const {
	if (maxCount <= 0) {
		return 0;
	}
	int count = 0;
	for (int r = 0; r < kMapHeight; ++r) {
		for (int c = 0; c < kMapWidth; ++c) {
			if (tiles_[r][c] == 2) {
				outX[count] = static_cast<float>(c * kMapChipSize);
				outY[count] = static_cast<float>(r * kMapChipSize);
				count++;
				if (count >= maxCount) {
					return count;
				}
			}
		}
	}
	return count;
}

void Map::ClearWeaknessTileAtWorldPos(float x, float y) {
	if (kMapChipSize <= 0) {
		return;
	}
	int col = static_cast<int>(std::floor(x / static_cast<float>(kMapChipSize)));
	int row = static_cast<int>(std::floor(y / static_cast<float>(kMapChipSize)));
	if (col >= 0 && col < kMapWidth && row >= 0 && row < kMapHeight) {
		if (tiles_[row][col] == 2) {
			tiles_[row][col] = 0;
		}
	}
}

void Map::ClearWeaknessTiles() {
	for (int r = 0; r < kMapHeight; ++r) {
		for (int c = 0; c < kMapWidth; ++c) {
			if (tiles_[r][c] == 2) {
				tiles_[r][c] = 0;
			}
		}
	}
}

void Map::ResolveOverlap(float& boxX, float& boxY, float boxW, float boxH) const {
	if (kMapChipSize <= 0 || boxW <= 0.0f || boxH <= 0.0f) {
		return;
	}

	const float fTile = static_cast<float>(kMapChipSize);
	const float eps = 0.001f;

	int leftCol = (std::max)(0, static_cast<int>(std::floor(boxX / fTile)));
	int rightCol = (std::min)(kMapWidth - 1, static_cast<int>(std::floor((boxX + boxW - eps) / fTile)));
	int topRow = (std::max)(0, static_cast<int>(std::floor(boxY / fTile)));
	int bottomRow = (std::min)(kMapHeight - 1, static_cast<int>(std::floor((boxY + boxH - eps) / fTile)));

	for (int r = topRow; r <= bottomRow; ++r) {
		for (int c = leftCol; c <= rightCol; ++c) {
			if (!IsSolid(c, r)) {
				continue;
			}

			float tileLeft = static_cast<float>(c) * fTile;
			float tileRight = static_cast<float>(c + 1) * fTile;
			float tileTop = static_cast<float>(r) * fTile;
			float tileBottom = static_cast<float>(r + 1) * fTile;

			float overlapLeft = (boxX + boxW) - tileLeft;
			float overlapRight = tileRight - boxX;
			float overlapTop = (boxY + boxH) - tileTop;
			float overlapBottom = tileBottom - boxY;

			if (overlapLeft <= 0.0f || overlapRight <= 0.0f || overlapTop <= 0.0f || overlapBottom <= 0.0f) {
				continue;
			}

			float minOverlap = overlapLeft;
			int dir = 0;

			if (overlapRight < minOverlap) { minOverlap = overlapRight; dir = 1; }
			if (overlapTop < minOverlap) { minOverlap = overlapTop;   dir = 2; }
			if (overlapBottom < minOverlap) { minOverlap = overlapBottom; dir = 3; }

			if (dir == 0) boxX -= overlapLeft;
			else if (dir == 1) boxX += overlapRight;
			else if (dir == 2) boxY -= overlapTop;
			else if (dir == 3) boxY += overlapBottom;
		}
	}
}