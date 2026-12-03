#include "map.h"
#include <Novice.h>
#include <algorithm>
#include <cmath>

namespace {
	// タイル種別：0 = 通行可, 1 = 壁, 2 = 弱点配置タイル

	// 通常フェーズ 0（100%〜75%超）
	const int kPhase0Map[kMapHeight][kMapWidth] = {
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,1 },
		{ 1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0,0,0,0,0,0,0,1,0,0,0,0,1 },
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
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,1,1,1,1,1,1,1,1,1,2,0,0,0,0,0,0,1 },
		{ 1,1,1,1,1,1,1,1,0,0,0,0,0,1,1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,1 },
		{ 1,1,1,1,1,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,1,1,0,0,0,1 },
		{ 1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,1,0,0,0,0,0,0,1,1,0,0,2,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 },
		{ 1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1 }
	};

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
		case 1:  return kWeak75Map; // HP 75% 弱点専用マップ
		case 2:  return kWeak50Map; // HP 50% 弱点専用マップ
		case 3:  return kWeak25Map; // HP 25% 弱点専用マップ
		default: return kPhase0Map;
		}
	}

	void CopyLayout(int dst[kMapHeight][kMapWidth], const int (*src)[kMapWidth]) {
		for (int r = 0; r < kMapHeight; ++r) {
			for (int c = 0; c < kMapWidth; ++c) {
				int v = src[r][c];
				dst[r][c] = (v == 1 || v == 2) ? v : 0;
			}
		}
	}
}

void Map::Initialize() {
	currentPhase_ = 0;
	isWeaknessMap_ = false;
	shiftCount_ = 0;
	CopyLayout(tiles_, kPhase0Map);
}

void Map::SetPhaseMap(int phase) {
	int clampedPhase = (std::max)(0, (std::min)(3, phase));
	CopyLayout(tiles_, GetNormalLayoutByPhase(clampedPhase));
	currentPhase_ = clampedPhase;
	isWeaknessMap_ = false;
	shiftCount_++;
}

void Map::SetWeaknessMap(int weakPhase) {
	int clampedWeak = (std::max)(1, (std::min)(3, weakPhase));
	CopyLayout(tiles_, GetWeaknessLayoutByPhase(clampedWeak));
	currentPhase_ = clampedWeak;
	isWeaknessMap_ = true;
	shiftCount_++;
	std::srand(static_cast<unsigned int>(std::time(nullptr)));

	for (int y = 0; y < kMapHeight; y++) {
		for (int x = 0; x < kMapWidth; x++) {
			mapData_[y][x] = initialMapData_[y][x];
		}
	}

	shiftCount_ = 0;
	shiftTimer_ = shiftInterval_;
	shiftEffectTimer_ = 0;
}

void Map::Update() {
}

void Map::Draw() const {
	unsigned int wallColor = 0x3A4A66FF;
	if (isWeaknessMap_) {
		if (currentPhase_ == 1) wallColor = 0x887722FF; // 75%弱点専用マップ色
		else if (currentPhase_ == 2) wallColor = 0x885522FF; // 50%弱点専用マップ色
		else wallColor = 0x882244FF; // 25%弱点専用マップ色
	}
	else {
		if (currentPhase_ == 1) wallColor = 0x3A6658FF;
		else if (currentPhase_ == 2) wallColor = 0x66523AFF;
		else if (currentPhase_ == 3) wallColor = 0x663A48FF;
	}

	for (int r = 0; r < kMapHeight; ++r) {
		for (int c = 0; c < kMapWidth; ++c) {
			int x = c * kMapChipSize;
			int y = r * kMapChipSize;

			if (tiles_[r][c] == 1) {
				Novice::DrawBox(x, y, kMapChipSize, kMapChipSize, 0.0f, wallColor, kFillModeSolid);
				Novice::DrawBox(x, y, kMapChipSize, kMapChipSize, 0.0f, 0x99BBDDFF, kFillModeWireFrame);
			}
			else if (tiles_[r][c] == 2) {
				// 弱点タイル（'2'）の目印表示
				Novice::DrawBox(x + 8, y + 8, kMapChipSize - 16, kMapChipSize - 16, 0.0f, 0xFFAA0044, kFillModeSolid);
				Novice::DrawBox(x + 4, y + 4, kMapChipSize - 8, kMapChipSize - 8, 0.0f, 0xFFDD00FF, kFillModeWireFrame);
			}
		}
	}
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
	if (shiftEffectTimer_ > 0) {
		shiftEffectTimer_--;
	}

	// タイマーを減らし、0になったら地殻変動を起こす
	shiftTimer_--;
	if (shiftTimer_ <= 0) {
		TriggerCrustalShift();
		shiftTimer_ = shiftInterval_;
	}
}

// ランダムに地殻変動を起こす
void Map::TriggerCrustalShift() {
	// 地殻変動の回数を増やす
	shiftCount_++;

	shiftEffectTimer_ = 15; // 15フレームだけブロックの色を変えて変動を分かりやすくする

	// 1. まず外周（上2行・下2行・左右1列）以外の内部を一旦リセット
	for (int y = 2; y < kMapHeight - 2; y++) {
		for (int x = 1; x < kMapWidth - 1; x++) {
			mapData_[y][x] = kEmpty;
		}
	}

	// 2. ランダムな位置に「地面からせり上がる柱」を生成（3〜5本）
	int pillarCount = 3 + (std::rand() % 3);
	for (int i = 0; i < pillarCount; i++) {
		// ボスのいる右端エリア(x >= 23)やプレイヤー初期位置付近を避けつつランダム配置
		int px = 3 + (std::rand() % 20);
		int height = 2 + (std::rand() % 7); // 高さ 2〜8マス

		for (int h = 0; h < height; h++) {
			int py = (kMapHeight - 3) - h; // 床(y=14)から上へ積み上げる
			if (py >= 2) {
				mapData_[py][px] = kGround;
			}
		}
	}

	// 3. ランダムな位置に「天井から垂れ下がる鍾乳石（反射壁）」を生成（2〜4本）
	int ceilingCount = 2 + (std::rand() % 3);
	for (int i = 0; i < ceilingCount; i++) {
		int cx = 2 + (std::rand() % 23);
		int length = 2 + (std::rand() % 6); // 長さ 2〜7マス

		for (int l = 0; l < length; l++) {
			int cy = 2 + l; // 天井(y=2)から下へ伸ばす
			if (cy < kMapHeight - 4) { // プレイヤーが通れる隙間は最低限残す
				mapData_[cy][cx] = kGround;
			}
		}
	}

	// 4. 空中に浮かぶ「反射用の浮島ブロック」をランダム生成（1〜2個）
	int islandCount = 1 + (std::rand() % 2);
	for (int i = 0; i < islandCount; i++) {
		int ix = 5 + (std::rand() % 16);
		int iy = 5 + (std::rand() % 6);
		int width = 2 + (std::rand() % 3); // 横幅 2〜4マス

		for (int w = 0; w < width; w++) {
			if (ix + w < kMapWidth - 2) {
				mapData_[iy][ix + w] = kGround;
			}
		}
	}
}

// マップの描画
void Map::Draw() {
	// 地殻変動の直前はブロックを少し黄色っぽく点滅させて予兆を出す
	unsigned int blockColor = WHITE;
	if (shiftEffectTimer_ > 0) {
		blockColor = 0xFFCC66FF; // 変動直後はオレンジ色に光る
	}
	else if (shiftTimer_ < 60 && (shiftTimer_ / 5) % 5 == 0) {
		blockColor = 0xFFFF88FF; // 変動1秒前から黄色く点滅して予兆を知らせる
	}

	for (int y = 0; y < kMapHeight; y++) {
		for (int x = 0; x < kMapWidth; x++) {
			if (mapData_[y][x] == kGround) {
				Novice::DrawBox(
					x * kMapChipSize,
					y * kMapChipSize,
					kMapChipSize,
					kMapChipSize,
					0.0f,
					blockColor,
					kFillModeSolid
				);
			}
		}
	}
}

// マップチップの当たり判定
bool Map::IsSolid(int mapX, int mapY) const {
	// マップの範囲外
	if (mapX < 0 || mapX >= kMapWidth ||
		mapY < 0 || mapY >= kMapHeight) {
		return false;
	}

	// 地面ならtrue
	return mapData_[mapY][mapX] == kGround;

}

bool Map::IsSolidWorld(float x, float y) const {
	if (kMapChipSize <= 0) {
		return false;
	}
	int col = static_cast<int>(std::floor(x / static_cast<float>(kMapChipSize)));
	int row = static_cast<int>(std::floor(y / static_cast<float>(kMapChipSize)));
	return IsSolid(col, row);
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
			if (overlapBottom < minOverlap) { minOverlap = overlapBottom;dir = 3; }

			if (dir == 0) boxX -= overlapLeft;
			else if (dir == 1) boxX += overlapRight;
			else if (dir == 2) boxY -= overlapTop;
			else if (dir == 3) boxY += overlapBottom;
		}
	}

	int mapX = static_cast<int>(floorf(x / kMapChipSize));
	int mapY = static_cast<int>(floorf(y / kMapChipSize));

	return IsSolid(mapX, mapY);
}