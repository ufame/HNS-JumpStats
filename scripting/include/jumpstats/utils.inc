stock bool:is_jumpstats_hud_recipient(const viewer, const player) {
	if (!is_user_connected(viewer) || is_user_hltv(viewer)) {
		return false;
	}

	if (viewer == player) {
		return true;
	}

	if (is_user_alive(viewer) || g_isUserSpec[viewer] != player) {
		return false;
	}

	new iMode = get_entvar(viewer, var_iuser1);
	return is_jumpstats_observer_mode(iMode) && get_member(viewer, m_hObserverTarget) == player;
}

stock bool:is_jumpstats_observer_mode(const iMode) {
	switch (iMode) {
		case OBS_CHASE_LOCKED, OBS_CHASE_FREE, OBS_IN_EYE, OBS_MAP_CHASE: {
			return true;
		}
	}

	return false;
}

stock update_jumpstats_observer_target(const id, iMode) {
	new iCurrentMode = get_entvar(id, var_iuser1);
	if (iMode != iCurrentMode) {
		iMode = iCurrentMode;
	}

	new iTarget;
	if (!is_user_hltv(id) && !is_user_alive(id) && is_jumpstats_observer_mode(iMode)) {
		iTarget = get_member(id, m_hObserverTarget);

		if (iTarget < 1 || iTarget > MaxClients || !is_user_alive(iTarget)) {
			iTarget = 0;
		}
	}

	if (g_isUserSpec[id] != iTarget) {
		clear_jumpstats_hud(id);
		g_isUserSpec[id] = iTarget;
	}
}

stock clear_jumpstats_hud(const id) {
	clear_jumpstats_hud_channel(id, g_pCvar[c_iSpeed]);
	clear_jumpstats_hud_channel(id, g_pCvar[c_iPre]);
	clear_jumpstats_hud_channel(id, g_pCvar[c_iStats]);
}

stock clear_jumpstats_hud_channel(const id, const iChannel) {
	set_hudmessage(0, 0, 0, -1.0, -1.0, 0, 0.0, 0.0, 0.0, 0.0, iChannel);
	show_hudmessage(id, " ");
}

stock reset_jump_geometry(id) {
	g_bJumpOffEdgeFound[id] = false;
	arrayset(g_flJumpOffOrigin[id], 0.0, 3);
	arrayset(g_flJumpOffNormal[id], 0.0, 3);
}

stock reset_stats(id) {
	g_eWhichJump[id] = jt_Not;

	arrayset(g_eJumpstats[id], 0, JUMPSTATS);
	g_eJumpstats[id][js_iJumpBlock] = 1000;
	reset_jump_geometry(id);

	arrayset(g_ePreStats[id], false, PRESTATS);

	reset_strafes(id);

	g_iVerInfo[id] = IS_MIDDLE;
	g_flDuckFirstZ[id] = 0.0;
	g_flJumpFirstZ[id] = 0.0;

	g_eDuckType[id] = IS_DUCK_NOT;
	for (new i = 0; i < NDUCKS; i++) {
   		arrayset(g_eDuckData[id][i], 0, STATS_DUCKS);
	}
	g_iDucks[id] = 0;

	g_eJumpType[id] = IS_JUMP_NOT;
	for (new i = 0; i < NJUMPS; i++) {
   		arrayset(g_eJumpData[id][i], 0, STATS_JUMPS);
	}
	g_iJumps[id] = 0;

	g_eFailJump[id] = fj_good;

	arrayset(g_flFirstJump[id], 0.0, 3);

	g_isLadderBhop[id] = false;
	g_bJumpAboveStart[id] = false;
	g_bLdjAboveStart[id] = false;
	g_flLdjStartCos[id] = 0.0;
	g_flLdjEndCos[id] = 0.0;
	g_isFalling[id] = false;
	g_isTouched[id] = false;
	g_bSlide[id] = false;
	g_bPrevSlide[id] = false;
	reset_bug_stats(id);
	reset_all_series(id);

	g_iDetectHJ[id] = 0;
	g_flStartSpeed[id] = 0.0;
}

stock reset_bug_stats(id) {
	arrayset(g_eJumpBugData[id], 0, JUMPBUG_DATA);
	arrayset(g_eEdgeBugData[id], 0, EDGEBUG_DATA);
}

stock reset_series(id, SeriesType:iType) {
	arrayset(g_eSeriesData[id][iType], 0, SERIES_DATA);

	switch (iType) {
		case series_Bhop: {
			for (new i = 0; i < MAX_SERIES_MOVES; i++) {
				arrayset(g_eBhopSeriesMoves[id][i], 0, BHOP_SERIES_MOVE);
			}
		}
	}
}

stock reset_all_series(id) {
	for (new iType = 0; iType < _:series_Count; iType++) {
		reset_series(id, SeriesType:iType);
	}
}

stock start_series(id, SeriesType:iType) {
	reset_series(id, iType);
	g_eSeriesData[id][iType][SERIES_ACTIVE] = true;
}

stock bool:is_series_active(id, SeriesType:iType) {
	return g_eSeriesData[id][iType][SERIES_ACTIVE];
}

stock reset_strafes(id) {
	for (new i = 0; i < NSTRAFES; i++) {
		arrayset(g_eStrafeStats[id][i], 0, StrafeStats);
	}

	g_iStrafes[id] = 0;
	g_iStrAllEff[id] = 0;
	g_flStrGain[id] = 0.0;
	g_iOldStrButtons[id] = 0;
}

stock Float:velocity_view_cos(Float:flVelocity[3], Float:flYaw) {
	new Float:flSpeed = vector_hor_length(flVelocity);
	if (flSpeed <= 0.0) {
		return 0.0;
	}

	return (floatcos(flYaw, degrees) * flVelocity[0] + floatsin(flYaw, degrees) * flVelocity[1]) / flSpeed;
}

stock Float:vector_hor_length(Float:flVel[3]) {
	new Float:flNorma = floatpower(flVel[0], 2.0) + floatpower(flVel[1], 2.0);
	if (flNorma > 0.0)
		return floatsqroot(flNorma);

	return 0.0;
}

stock Float:vector_hor_distance(Float:origin1[3], Float:origin2[3]) {
	new Float:delta[3];
	delta[0] = origin1[0] - origin2[0];
	delta[1] = origin1[1] - origin2[1];
	delta[2] = 0.0;
	return vector_hor_length(delta);
}

stock bool:normalize_ladder_start_height(id, Float:flStartOrigin[3], &Float:flNormalizedZ) {
	static const Float:flOffsets[4][2] = {
		{ -16.0, 0.0 },
		{ 16.0, 0.0 },
		{ 0.0, -16.0 },
		{ 0.0, 16.0 }
	};

	new Float:flDestination[3], Float:flTraceEnd[3];
	new iTrace = create_tr2();

	for (new i = 0; i < sizeof flOffsets; i++) {
		flDestination[0] = flStartOrigin[0] + flOffsets[i][0];
		flDestination[1] = flStartOrigin[1] + flOffsets[i][1];
		flDestination[2] = flStartOrigin[2] - 28.0;

		engfunc(EngFunc_TraceHull, flStartOrigin, flDestination, DONT_IGNORE_MONSTERS, HULL_HEAD, id, iTrace);

		new Float:flFraction;
		get_tr2(iTrace, TR_flFraction, flFraction);
		if (flFraction < 1.0) {
			get_tr2(iTrace, TR_vecEndPos, flTraceEnd);
			flNormalizedZ = flTraceEnd[2] + 18.0;
			free_tr2(iTrace);
			return true;
		}
	}

	free_tr2(iTrace);
	return false;
}

stock bool:isPlayerSliding(id) {
	new Float:origin[3], Float:dest[3];
	get_entvar(id, var_origin, origin);
	dest = origin;
	dest[2] -= 2.0;

	engfunc(EngFunc_TraceHull, origin, dest, IGNORE_MONSTERS, g_bInDuck[id] ? HULL_HEAD : HULL_HUMAN, id, 0);

	new Float:flFraction;
	get_tr2(0, TR_flFraction, flFraction);
	if (flFraction >= 1.0) {
		return false;
	}

	new Float:flPlaneNormal[3];
	get_tr2(0, TR_vecPlaneNormal, flPlaneNormal);

	return flPlaneNormal[2] > 0.0 && flPlaneNormal[2] <= 0.7;
}


stock detect_hj(id, Float:flOrigin[3], Float:VerOrigin) {
	new Float:flStarthj[3];
	flStarthj[0] = flOrigin[0];
	flStarthj[1] = flOrigin[1];
	flStarthj[2] = VerOrigin + 28.0;

	new Float:flStophj[3];
	flStophj[0] = flOrigin[0];
	flStophj[1] = flOrigin[1];
	flStophj[2] = flStarthj[2] - 133.0;

	engfunc(EngFunc_TraceLine, flStarthj, flStophj, IGNORE_MONSTERS, id, 0);

	new Float:flEndHJ[3];

	get_tr2(0, TR_vecEndPos, flEndHJ);

	if (flStarthj[2] - flEndHJ[2] < 133.0 && (flStarthj[2] - flEndHJ[2] - 64) != 0 && (flStarthj[2] - flEndHJ[2] - 64) > 0 && g_iDetectHJ[id] != 1) {
		g_iDetectHJ[id] = 2;
	}

	if (flStarthj[2] - flEndHJ[2] >= 133.0 && g_iDetectHJ[id] != 2) {
		g_iDetectHJ[id] = 1;
	}
}

public get_colorchat_by_distance(id, aDistance[ChatDist], JumpType:iJumpType) {
	new bool:isSotka = bool:(get_movevar(mv_airaccelerate) > 10.0);

	if (g_ePreStats[id][ptLadderBhop] && iJumpType == jt_BhopJump || iJumpType ==  jt_StandUpBhopJump || iJumpType ==  jt_BhopInDuck) {
		aDistance[god] = isSotka ? 270 : 260;
		aDistance[leet] = isSotka ? 265 : 255;
		aDistance[holy] = isSotka ? 260 : 250;
		aDistance[pro] = isSotka ? 255 : 245;
		aDistance[good] = isSotka ? 250 : 240;

		return PLUGIN_HANDLED;
	}

	switch (iJumpType) {
		case jt_LongJump, jt_HighJump: {
			aDistance[god] = isSotka ? 260 : 255;
			aDistance[leet] = isSotka ? 255 : 253;
			aDistance[holy] = isSotka ? 250 : 250;
			aDistance[pro] = 245;
			aDistance[good] = 240;
		}
		case jt_CountJump, jt_StandUPCountJump, jt_WeirdJump: {
			aDistance[god] = 270;
			aDistance[leet] = 265;
			aDistance[holy] = 260;
			aDistance[pro] = 255;
			aDistance[good] = 250;
		}
		case jt_Multi_CountJump, jt_Multi_StandUPCountJump: {
			aDistance[god] = isSotka ? 270 : 260;
			aDistance[leet] = isSotka ? 265 : 255;
			aDistance[holy] = isSotka ? 260 : 250;
			aDistance[pro] = isSotka ? 255 : 245;
			aDistance[good] = isSotka ? 250 : 240;
		}
		case jt_LadderJump: {
			aDistance[god] = 190;
			aDistance[leet] = 180;
			aDistance[holy] = 170;
			aDistance[pro] = 160;
			aDistance[good] = 150;
		}
		case jt_BhopJump, jt_StandUpBhopJump, jt_MultiBhopJump, jt_MultiStandUpBhopJump: {
			aDistance[god] = 247;
			aDistance[leet] = 245;
			aDistance[holy] = 240;
			aDistance[pro] = 235;
			aDistance[good] = 230;
		}
		case jt_BhopInDuck, jt_DuckBhopJump, jt_MultiBhopInDuck, jt_MultiDuckBhopJump: {
			aDistance[god] = 220;
			aDistance[leet] = 217;
			aDistance[holy] = 215;
			aDistance[pro] = 210;
			aDistance[good] = 205;
		}
	}

	return PLUGIN_HANDLED;
}

stock bool:trace_jumpoff_axis_edge(id, iAxis, iSign, Float:flTraceHeight, iHull,
	Float:flEdgeOrigin[3], Float:flEdgeNormal[3]) {
	new Float:flStart[3], Float:flDestination[3];
	flStart = g_flPrevOrigin[id];
	flDestination = g_flPrevOrigin[id];
	flStart[iAxis] += JUMP_EDGE_TRACE_DISTANCE * float(iSign);
	flStart[2] -= flTraceHeight;
	flDestination[2] -= flTraceHeight;

	new iTrace = create_tr2();
	engfunc(EngFunc_TraceHull, flStart, flDestination, DONT_IGNORE_MONSTERS, iHull, id, iTrace);

	new Float:flFraction;
	get_tr2(iTrace, TR_flFraction, flFraction);
	if (flFraction >= 1.0 || get_tr2(iTrace, TR_StartSolid) || get_tr2(iTrace, TR_AllSolid)) {
		free_tr2(iTrace);
		return false;
	}

	get_tr2(iTrace, TR_vecPlaneNormal, flEdgeNormal);
	if (flEdgeNormal[2] > 0.7) {
		free_tr2(iTrace);
		return false;
	}

	get_tr2(iTrace, TR_vecEndPos, flEdgeOrigin);
	free_tr2(iTrace);
	return true;
}

stock bool:trace_jumpoff_direction_edge(id, Float:flDirection[3], Float:flTraceHeight, iHull,
	Float:flEdgeOrigin[3], Float:flEdgeNormal[3]) {
	new Float:flStart[3], Float:flDestination[3];
	flStart = g_flPrevOrigin[id];
	flDestination = g_flPrevOrigin[id];
	flStart[0] += JUMP_EDGE_TRACE_DISTANCE * flDirection[0];
	flStart[1] += JUMP_EDGE_TRACE_DISTANCE * flDirection[1];
	flStart[2] -= flTraceHeight;
	flDestination[2] -= flTraceHeight;

	new iTrace = create_tr2();
	engfunc(EngFunc_TraceHull, flStart, flDestination, DONT_IGNORE_MONSTERS, iHull, id, iTrace);

	new Float:flFraction;
	get_tr2(iTrace, TR_flFraction, flFraction);
	if (flFraction >= 1.0 || get_tr2(iTrace, TR_StartSolid) || get_tr2(iTrace, TR_AllSolid)) {
		free_tr2(iTrace);
		return false;
	}

	get_tr2(iTrace, TR_vecPlaneNormal, flEdgeNormal);
	if (flEdgeNormal[2] > 0.7) {
		free_tr2(iTrace);
		return false;
	}

	get_tr2(iTrace, TR_vecEndPos, flEdgeOrigin);
	free_tr2(iTrace);
	return true;
}

stock calc_jumpoff_edge(id) {
	reset_jump_geometry(id);
	g_eJumpstats[id][js_flJof] = 0.0;
	g_eJumpstats[id][js_flLanding] = 0.0;
	g_eJumpstats[id][js_iJumpBlock] = 1000;

	new iHull = g_bPrevInDuck[id] ? HULL_HEAD : HULL_HUMAN;
	new Float:flDestination[3];
	flDestination = g_flPrevOrigin[id];
	flDestination[2] -= 10.0;

	new iTrace = create_tr2();
	engfunc(EngFunc_TraceHull, g_flPrevOrigin[id], flDestination, DONT_IGNORE_MONSTERS, iHull, id, iTrace);

	new Float:flFraction;
	new Float:flGroundNormal[3];
	get_tr2(iTrace, TR_flFraction, flFraction);
	get_tr2(iTrace, TR_vecPlaneNormal, flGroundNormal);
	free_tr2(iTrace);

	if (flFraction >= 1.0 || flGroundNormal[2] < 0.7) {
		return;
	}

	new Float:flTraceHeight = 0.1 + 10.0 * flFraction;
	new Float:flDirection[3];
	flDirection = g_flPrevVelocity[id];
	new Float:flHorSpeed = vector_hor_length(flDirection);
	if (flHorSpeed <= 0.1) {
		flDirection = g_flVelocity[id];
		flHorSpeed = vector_hor_length(flDirection);
	}
	if (flHorSpeed > 0.1) {
		flDirection[0] /= flHorSpeed;
		flDirection[1] /= flHorSpeed;
	}

	new Float:flOriginMove[3], Float:flNormalMove[3];
	new bool:bHasMove = bool:(flHorSpeed > 0.1
		&& trace_jumpoff_direction_edge(id, flDirection, flTraceHeight, iHull, flOriginMove, flNormalMove));
	new Float:flOriginX[3], Float:flNormalX[3], bool:bHasX;
	new Float:flOriginY[3], Float:flNormalY[3], bool:bHasY;

	if (floatabs(g_flPrevVelocity[id][0]) > 0.01) {
		bHasX = trace_jumpoff_axis_edge(id, 0, g_flPrevVelocity[id][0] > 0.0 ? 1 : -1,
			flTraceHeight, iHull, flOriginX, flNormalX);
	}
	if (floatabs(g_flPrevVelocity[id][1]) > 0.01) {
		bHasY = trace_jumpoff_axis_edge(id, 1, g_flPrevVelocity[id][1] > 0.0 ? 1 : -1,
			flTraceHeight, iHull, flOriginY, flNormalY);
	}

	if (!bHasMove && !bHasX && !bHasY) {
		return;
	}

	if (bHasMove) {
		g_flJumpOffOrigin[id] = flOriginMove;
		g_flJumpOffNormal[id] = flNormalMove;
	} else if (bHasX && (!bHasY || vector_hor_distance(g_flPrevOrigin[id], flOriginX)
		<= vector_hor_distance(g_flPrevOrigin[id], flOriginY))) {
		g_flJumpOffOrigin[id] = flOriginX;
		g_flJumpOffNormal[id] = flNormalX;
	} else {
		g_flJumpOffOrigin[id] = flOriginY;
		g_flJumpOffNormal[id] = flNormalY;
	}
	g_bJumpOffEdgeFound[id] = true;

	new Float:flJumpOff =
		(g_flJumpOffOrigin[id][0] - g_flPrevOrigin[id][0]) * g_flJumpOffNormal[id][0]
		+ (g_flJumpOffOrigin[id][1] - g_flPrevOrigin[id][1]) * g_flJumpOffNormal[id][1];

	if (flJumpOff > JUMP_GEOMETRY_EPSILON && flJumpOff <= JUMP_EDGE_TRACE_DISTANCE) {
		g_eJumpstats[id][js_flJof] = flJumpOff - JUMP_GEOMETRY_EPSILON;
		show_jof(id, g_eJumpstats[id][js_flJof]);
	}

}

stock calc_landing_block(id, Float:flFinishOrigin[3], bool:bAirFinish) {
	g_eJumpstats[id][js_iJumpBlock] = 1000;
	g_eJumpstats[id][js_flLanding] = 0.0;

	if (!g_bJumpOffEdgeFound[id]) {
		return;
	}

	new Float:flDirection[3];
	flDirection = g_flPrevVelocity[id];
	new Float:flHorSpeed = vector_hor_length(flDirection);
	if (flHorSpeed <= 0.1) {
		flDirection = g_flVelocity[id];
		flHorSpeed = vector_hor_length(flDirection);
	}
	if (flHorSpeed <= 0.1) {
		return;
	}

	flDirection[0] /= flHorSpeed;
	flDirection[1] /= flHorSpeed;

	new Float:flStart[3], Float:flDestination[3];
	flStart = flFinishOrigin;
	flDestination = flFinishOrigin;
	if (bAirFinish) {
		flDestination[0] += JUMP_EDGE_TRACE_DISTANCE * flDirection[0];
		flDestination[1] += JUMP_EDGE_TRACE_DISTANCE * flDirection[1];
	} else {
		flStart[0] -= JUMP_EDGE_TRACE_DISTANCE * flDirection[0];
		flStart[1] -= JUMP_EDGE_TRACE_DISTANCE * flDirection[1];
	}
	flStart[2] -= 0.1;
	flDestination[2] -= 0.1;

	new iTrace = create_tr2();
	new iHull = g_bInDuck[id] ? HULL_HEAD : HULL_HUMAN;
	engfunc(EngFunc_TraceHull, flStart, flDestination, DONT_IGNORE_MONSTERS, iHull, id, iTrace);

	new Float:flFraction;
	get_tr2(iTrace, TR_flFraction, flFraction);
	if (flFraction >= 1.0 || get_tr2(iTrace, TR_AllSolid)) {
		free_tr2(iTrace);
		return;
	}

	new Float:flLandOrigin[3], Float:flLandNormal[3];
	get_tr2(iTrace, TR_vecEndPos, flLandOrigin);
	get_tr2(iTrace, TR_vecPlaneNormal, flLandNormal);
	free_tr2(iTrace);

	new Float:flLanding =
		(flLandOrigin[0] - flFinishOrigin[0]) * flLandNormal[0]
		+ (flLandOrigin[1] - flFinishOrigin[1]) * flLandNormal[1];
	if (bAirFinish) {
		flLanding = -flLanding;
	}
	if (flLanding <= JUMP_GEOMETRY_EPSILON || flLanding > JUMP_EDGE_TRACE_DISTANCE) {
		return;
	}
	flLanding -= JUMP_GEOMETRY_EPSILON;

	new Float:flEndZ = flFinishOrigin[2] + (g_bInDuck[id] ? 18.0 : 0.0);
	if (floatabs(flEndZ - g_flFirstJump[id][2]) > JUMP_GEOMETRY_EPSILON) {
		return;
	}

	new Float:flNormalDot = g_flJumpOffNormal[id][0] * flLandNormal[0]
		+ g_flJumpOffNormal[id][1] * flLandNormal[1];
	if (flNormalDot > -0.95) {
		return;
	}

	new Float:flBlock = 32.0
		+ (flLandOrigin[0] - g_flJumpOffOrigin[id][0]) * g_flJumpOffNormal[id][0]
		+ (flLandOrigin[1] - g_flJumpOffOrigin[id][1]) * g_flJumpOffNormal[id][1]
		+ JUMP_GEOMETRY_EPSILON * 2.0;
	new Float:flMeasuredDistance = flBlock + g_eJumpstats[id][js_flJof] + flLanding;
	if (flBlock <= 0.0 || flBlock >= 320.0
	|| flMeasuredDistance > g_eJumpstats[id][js_flDistance] + 10.0
	|| flBlock + g_eJumpstats[id][js_flJof] >= g_eJumpstats[id][js_flDistance]) {
		return;
	}

	g_eJumpstats[id][js_iJumpBlock] = floatround(flBlock, floatround_round);
	g_eJumpstats[id][js_flLanding] = flLanding;
}
