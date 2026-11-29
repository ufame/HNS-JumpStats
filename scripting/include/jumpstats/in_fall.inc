const Float:FALLRUN_MIN_GROUND_NORMAL_Z = 0.7;
const Float:FALLRUN_MAX_GROUND_NORMAL_Z = 0.999;

stock in_fall_js(id, iFog, bool:isDuck, bool:isJump) {
	new Float:flPlayerGravity;
	get_entvar(id, var_gravity, flPlayerGravity);

	new Float:flFallThreshold = (g_pCvar[c_iGravity] / 2.0) * flPlayerGravity * g_flPrevFrameTime[id];
	if (g_bPrevLadder[id] || g_bSlide[id]
	|| g_flVelocity[id][2] > -flFallThreshold + 0.001) {
		return;
	}

	new bool:bBoost = bool:(iFog == 1
		&& g_flPrevHorSpeed[id] > g_flOldHorSpeed[id] + 5.0);

	if (bBoost) {
		ready_boost_stats(id, g_flOldHorSpeed[id], g_flPrevHorSpeed[id]);
	}

	if (isDuck || isJump) {
		return;
	}

	new bool:bRecentDuck = bool:(g_bPrevInDuck[id]
		|| g_bOldInDuck[0][id]
		|| g_bOldInDuck[1][id]);
	new bool:bFallRun = bool:(iFog <= 10
		&& bRecentDuck
		&& g_flFallGroundNormalZ[id] >= FALLRUN_MIN_GROUND_NORMAL_Z
		&& g_flFallGroundNormalZ[id] < FALLRUN_MAX_GROUND_NORMAL_Z);

	if (iFog > 10 || (!bBoost && !bFallRun)) {
		g_isFalling[id] = true;
		g_eJumpType[id] = IS_JUMP;
		g_iJumps[id] = 0;
		g_eJumpData[id][g_iJumps[id]][JUMP_PRE] = g_flHorSpeed[id];
		show_pre(id, PRE_FALL, g_flHorSpeed[id]);
	} else if (bBoost) {
		show_pre(id, PRE_BOOST, g_flOldHorSpeed[id], iFog, g_flPrevHorSpeed[id]);
	} else {
		show_pre(id, PRE_FALLRUN, g_flPreHorSpeed[id], iFog, g_flPrevHorSpeed[id], get_dd_fog_type(iFog));
	}
}

stock update_fall_ground_surface(id) {
	new Float:flDestination[3];
	flDestination = g_flOrigin[id];
	flDestination[2] -= 10.0;

	new iTrace = create_tr2();
	engfunc(EngFunc_TraceHull, g_flOrigin[id], flDestination, DONT_IGNORE_MONSTERS,
		g_bInDuck[id] ? HULL_HEAD : HULL_HUMAN, id, iTrace);

	new Float:flFraction;
	new Float:flGroundNormal[3];
	get_tr2(iTrace, TR_flFraction, flFraction);
	get_tr2(iTrace, TR_vecPlaneNormal, flGroundNormal);
	free_tr2(iTrace);

	g_flFallGroundNormalZ[id] = flFraction < 1.0 ? flGroundNormal[2] : 0.0;
}
