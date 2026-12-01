#include "MochiGame.h"
#include <EventData.h>
#include <MochiGraph.h>
#include <FPSCounter.h>
#include <websocket.h>
#include "MochiCD.h"
#include <MochiSystem.h>

bool MochiGame::bNoCD = true;

void MochiGame::ReadINI(const char* file) {
	CCINIClass* pINI = GameCreate<CCINIClass>();
	if (pINI) {
		CCFileClass* cfg = GameCreate<CCFileClass>(file);

		if (cfg) {
			if (cfg->Exists()) {
				pINI->ReadCCFile(cfg);
			}
			GameDelete(cfg);
		}
	}
};

double MochiGame::NowSeconds()
{
	unsigned int rate = FPSCounter::CurrentFrameRate;
	if (rate == 0) {
		return 0.0;
	}
	return static_cast<double>(FPSCounter::TotalFramesElapsed)
		/ static_cast<double>(rate);
}
std::vector<HouseClass*> MochiGame::GetSelectedObjectOwnerHouse() {
	std::vector<HouseClass*> HouseList;
	for (auto const& abs : ObjectClass::Array) {
		if (!abs) continue;
		auto obj = dynamic_cast<ObjectClass*>(abs);
		if (!obj) continue;
		if (obj->IsSelected == false) continue;
		if (HouseClass* pHouse = obj->GetOwningHouse()) {
			if (std::find(HouseList.begin(), HouseList.end(), pHouse) == HouseList.end()) {
				HouseList.push_back(pHouse);
			}
		}
	}
	return HouseList;
};

void MochiGame::SendMessageEx(wchar_t* msg, bool justShowAllied)
{
	if (msg == nullptr)
		return;

	// 最大单包 wchar 数量
	const int MAX_PER_PACK = 40;
	// 获取原始消息字符个数（不含L'\0'）
	int totalChar = (int)wcslen(msg);
	if (totalChar <= 0)
		return;

	// 计算总包数，向上取整
	int totalPackCount = (totalChar + MAX_PER_PACK - 1) / MAX_PER_PACK;

	// 循环分包发送
	for (int idx = 0; idx < totalPackCount; idx++)
	{
		// 当前起始偏移
		int offset = idx * MAX_PER_PACK;
		// 剩余还有多少字符
		int remain = totalChar - offset;
		// 本包取多少，最多40
		int take = remain > MAX_PER_PACK ? MAX_PER_PACK : remain;

		// currPackCount：已经发出多少包（从1开始计数）
		int currPackCount = idx + 1;

		MochiEvent::SendMessagePacketEx(
			msg + offset,
			take,
			justShowAllied,
			totalPackCount,
			currPackCount,
			idx
		);
	}
}
void MochiGame::DrawAllFactoryProduction() {

	for (FactoryClass* pFactory : FactoryClass::Array) {
		if (!pFactory) continue;
		if (!pFactory->Owner) continue;
		if (!pFactory->Object) continue;

		DrawFactoryProduction(pFactory);
	}

};
void MochiGame::DrawPassengersOnSelectObject(bool bShowEnemyPassengers)
{
	const int cameoWidth = 60;
	const int cameoHeight = 48;
	const int xSpace = 2;

	for (ObjectClass* obj : MochiGame::GetSelectedObjectList())
	{
		if (!obj) continue;

		// 先判阵营（AbstractClass 的虚函数，ObjectClass* 直接能调）
		if (obj->GetOwningHouse() != HouseClass::CurrentPlayer && !bShowEnemyPassengers)
			continue;

		TechnoClass* t = abstract_cast<TechnoClass*>(obj);
		if (!t) continue;
		int yOffset = t->GetType()->GetCameo()->Height / 2;
		PassengersClass& ps = t->Passengers;                  // +0x114
		if (ps.NumPassengers <= 0 || !ps.FirstPassenger) continue;

		// 每个物体每帧只算一次屏幕坐标
		std::pair<Point2D, bool> result = TacticalClass::Instance->CoordsToClient(t->GetCoords());
		if (!result.second) continue;                         // 不在视野内

		const int n = ps.NumPassengers;
		const int totalWidth = n * cameoWidth + (n - 1) * xSpace;

		int x = result.first.X - totalWidth / 2;              // 居中
		int y = result.first.Y - yOffset - cameoHeight;

		for (FootClass* p = ps.FirstPassenger; p;
			p = abstract_cast<FootClass*>(p->NextObject))    // ← 关键：next 在 +0x30
		{
			TechnoTypeClass* pType = p->GetTechnoType();
			if (!pType) continue;

			SHPStruct* cameo = p->GetType()->GetCameo();
			if (!cameo) { x += cameoWidth + xSpace; continue; }

			Point2D location{ x, y };

			RectangleStruct bounds = DSurface::ViewBounds;    // 裁剪矩形，别自己拼
			DSurface::Composite->DrawSHP(
				FileSystem::CAMEO_PAL, cameo, 0,
				&location, &bounds,
				BlitterFlags(0xE00),
				0, 0, ZGradient::Ground,
				1000, 0, nullptr, 0, 0, 0);

			x += cameoWidth + xSpace;                         // 无论画没画成都要推进
		}
	}
}

void MochiGame::DrawFactoryProduction(FactoryClass* pFactory)
{
	if (!pFactory) return;
	if (!pFactory->Owner) return;
	if (!pFactory->Object) return;
	for (const auto& building : pFactory->Owner->Buildings) {
		if (!building) {
			continue;
		}
		if (
			pFactory->Object->GetTechnoType()->WhatAmI() == AbstractType::Building ||
			pFactory->Object->GetTechnoType()->WhatAmI() == AbstractType::BuildingType) goto DRAW_FACTORY_PRODUCTION_SKIP_IF_NAVAL;

		if (pFactory->Object->GetTechnoType()->Naval) {
			if (!building->Type->Naval) continue; //如果工厂生产的单位是海军单位，但建筑不是海军建筑，则跳过
		}
		else {
			if (building->Type->Naval) continue; //如果工厂生产的单位不是海军单位，但建筑是海军建筑，则跳过
		}

	DRAW_FACTORY_PRODUCTION_SKIP_IF_NAVAL:
		if (pFactory->Object->GetTechnoType()->WhatAmI() != building->Type->Factory) continue; // Skip if the building's factory type doesn't match the factory's object type
		//if (!building->IsPrimaryFactory) continue; // Skip if it's not a primary factory
		int yOffset = building->GetType()->GetCameo()->Height / 2;
		const int cameoWidth = 60;
		const int cameoHeight = 48;
		SHPStruct* cameo = pFactory->Object->GetType()->GetCameo();
		const wchar_t* uiname = pFactory->Object->GetType()->UIName;
		std::pair<Point2D, bool> result = TacticalClass::Instance->CoordsToClient(building->GetCoords());
		if (!result.second) continue;
		Point2D location = result.first;
		location.Y -= yOffset; // Adjust the Y coordinate to be above the building

		RectangleStruct darkenBounds{ 0, 0, location.X + cameoWidth, location.Y + cameoHeight };
		DSurface::Composite->DrawSHP(
			FileSystem::CAMEO_PAL,
			cameo,
			0,
			&location,
			&darkenBounds,
			BlitterFlags(0xE00),
			0,
			0,
			ZGradient::Ground,
			1000,
			0,
			nullptr,
			0,
			0,
			0
		);
	}

};


std::vector<ObjectClass*> MochiGame::GetSelectedObjectList() {
	std::vector<ObjectClass*> ObjectList;
	for (auto const& abs : ObjectClass::Array) {
		if (!abs) continue;
		auto obj = dynamic_cast<ObjectClass*>(abs);
		if (!obj) continue;
		if (obj->IsSelected == false) continue;

		ObjectList.push_back(obj);
	}
	return ObjectList;
};

std::vector<ObjectClass*> MochiGame::GetEnemyObjectList() {
	std::vector<ObjectClass*> ObjectList;
	for (auto const& abs : ObjectClass::Array) {
		if (!abs) continue;

		auto obj = dynamic_cast<ObjectClass*>(abs);
		if (!obj) continue;
		if (!obj->GetOwningHouse()) continue;
		if (obj->GetOwningHouse() == HouseClass::CurrentPlayer) continue;
		if (obj->GetOwningHouse()->IsAlliedWith(HouseClass::CurrentPlayer)) continue;
		if (obj->GetOwningHouse()->IsNeutral() || obj->GetOwningHouse()->IsObserver() || obj->GetOwningHouse()->IsGameOver)  continue;
		ObjectList.push_back(obj);
	}
	return ObjectList;
}




void MochiGame::DrawAllGameObjectInfo(bool bFilterNotSelected, bool bFilterNotHouse)
{
	for (auto const& abs : ObjectClass::Array) {
		if (!abs) continue;

		auto obj = dynamic_cast<ObjectClass*>(abs);
		if (!obj) continue;
		if (bFilterNotHouse && !obj->GetOwningHouse()) continue;
		if (bFilterNotSelected && obj->IsSelected == false) continue;
		MochiGame::DrawObjectInfo(obj);
	}
};
void MochiGame::DrawObjectInfo(ObjectClass* obj) {
	wchar_t buf[512];
	std::pair<Point2D, bool> result = TacticalClass::Instance->CoordsToClient(obj->GetCoords());
	if (!result.second) {
		return;
	}
	Point2D loc = result.first;
	const char* id = obj->GetType()->ID;
	if (!id) return;
	int strength = obj->GetType()->Strength;
	int hp = obj->Health;
	const wchar_t* uiname = obj->GetType()->UIName;
	if (!uiname) uiname = L"";
	int len = 0;
	if (uiname == L"") {
		len = swprintf(buf, 512, L"%S %d/%d", id, hp, strength);
	}
	else {
		len = swprintf(buf, 512, L"%ls %d/%d", uiname, hp, strength);
	}
	int fontSize = 14;
	
	loc.Y += 20;
	
	//测试 
	ColorStruct Color = ColorStruct{ 128,128,128 };
	if (HouseClass* pHouse = obj->GetOwningHouse()) {
		Color = pHouse->Color;
	}
	MochiGraph::GraphData data=  MochiGraph::GetCharacterBitmap(
		buf,
		16,
		Color,
		1,
		MochiGraph::GetComplementColor(Color),
		1
	);
	loc.X -= data.Width / 2;
	MochiGraph::DrawGraphData(
		data,
		DSurface::Composite,
		loc
	);

};
void MochiGame::DrawHouseInfo() {
	wchar_t buf[512];
	std::vector<int> withNameHouseIndex;
	Point2D loc;
	loc.X = 0;
	const int AdvCommBarHeight = 32;
	int offset = AdvCommBarHeight;

	for (auto const& pHouse : HouseClass::Array) {
		if (!pHouse) {
			continue;
		}
		if (pHouse == HouseClass::FindNeutral() || pHouse == HouseClass::FindSpecial()) {
			continue;
		}
		if (pHouse->Defeated) {
			continue;
		}
		swprintf(
			buf,
			512,
			L"%ls %ls %d  ",
			MochiHouse::GetPlayerNameByHouseIndex(pHouse->ArrayIndex),
			L"\u8d44\u91d1:",
			pHouse->Available_Money()
		);
		auto wanted = Drawing::GetTextDimensions(buf, loc, (WORD)-1, 0, 0);

		auto h = DSurface::Composite->GetHeight();
		RectangleStruct rect = { 0, h - wanted.Height - offset, wanted.Width, wanted.Height };
		DSurface::Composite->FillRect(&rect, COLOR_BLACK);

		DSurface::Composite->DrawTextA(buf, 0, rect.Y, Drawing::RGB_To_Int(pHouse->Color));
		offset += wanted.Height;

	}

	withNameHouseIndex.clear();
};


void MochiGame::DrawBaseInfo() {
	wchar_t bufA[64];
	wchar_t bufB[64];
	wchar_t bufC[64];
	wchar_t bufD[64];
	int outlineSize = 1;
	Point2D p{};
	p.Y = 0;
	int offset = 0;
	int nGPU = 0;
	int nCPU = (int)CPU::Instance().Get();
	double byte2GB = 1.0 / (1024 * 1024 * 1024);
	MEMORYSTATUSEX lpBuffer;
	lpBuffer.dwLength = sizeof(lpBuffer);
	bool result = GlobalMemoryStatusEx(&lpBuffer);
	if (!result) return;

	double totalMemGB = lpBuffer.ullTotalPhys * byte2GB;
	double avaliMemGB = lpBuffer.ullAvailPhys * byte2GB;
	
	double usedMemeGB = totalMemGB - avaliMemGB;
	double nMEMP = (usedMemeGB/totalMemGB) * 100;
	int nEnemyCount = (int)MochiGame::GetEnemyObjectList().size();
	swprintf(
		bufA,
		64,
		L"CPU: %d%c ",
		(int)nCPU,
		L'%'      // 宽字符百分号，通过%c输出
	);
	swprintf(
		bufB,
		64,
		L"内存使用率: %d%c (%.2f GB/%.2f GB) ",
		(int)nMEMP,
		L'%',
		avaliMemGB,
		totalMemGB
	);
	swprintf(
		bufC,
		64,
		L"FPS: %d ",
		FPSCounter::CurrentFrameRate
	);
	swprintf(
		bufD,
		64,
		L"敌人单位数量: %d个 ",
		nEnemyCount
	);

	//auto wanted = Drawing::GetTextDimensions(buf, loc, (WORD)-1, 0, 0);
	auto wantedA = MochiGraph::GetTextDimension(bufA, false, 16, outlineSize, 0, "微软雅黑");
	auto wantedB = MochiGraph::GetTextDimension(bufB, false, 16, outlineSize, 0, "微软雅黑");
	auto wantedC = MochiGraph::GetTextDimension(bufC, false, 16, outlineSize, 0, "微软雅黑");
	auto wantedD = MochiGraph::GetTextDimension(bufD, false, 16, outlineSize, 0, "微软雅黑");
	auto h = DSurface::Composite->GetHeight();
	auto w = DSurface::Composite->GetWidth();
	p.X = w - wantedA.Width - wantedB.Width - wantedC.Width - wantedD.Width;
	RectangleStruct rect = { p.X - 2, p.Y, wantedA.Width + wantedB.Width + wantedC.Width + wantedD.Width + 2, wantedD.Height };
	DSurface::Composite->FillRect(&rect, COLOR_BLACK);
	
	p.X = w - wantedA.Width - wantedB.Width - wantedC.Width- wantedD.Width;
	MochiGraph::DrawText(bufA, DSurface::Composite, p, false, 16, ColorStruct(255, 0, 128), outlineSize, ColorStruct(255,255,255), 0, "微软雅黑");
	p.X = w - wantedB.Width - wantedC.Width - wantedD.Width;
	MochiGraph::DrawText(bufB, DSurface::Composite, p, false, 16, ColorStruct(255, 0, 255), outlineSize, ColorStruct(255, 255, 255), 0, "微软雅黑");
	p.X = w - wantedC.Width - wantedD.Width;
	MochiGraph::DrawText(bufC, DSurface::Composite, p, false, 16, ColorStruct(255, 128, 0), outlineSize, ColorStruct(255, 255, 255), 0, "微软雅黑");
	p.X = w - wantedD.Width;
	MochiGraph::DrawText(bufD, DSurface::Composite, p, false, 16, ColorStruct(255, 0, 64), outlineSize, ColorStruct(255, 255, 255), 0, "微软雅黑");
};



void MochiGame::PlayMovie(const char* fileName,
	int queueTheme,
	char useHiddenSurface1,
	char stretchMovie,
	char useHiddenSurface2,
	char setState1) {

	GameMode gameMode = *(GameMode*)0xA8B238;  //保存当前游戏模式
	*(GameMode*)0xA8B238 = GameMode::Campaign;
	Game::PlayMovie(
		fileName,
		queueTheme,
		useHiddenSurface1,
		stretchMovie,
		useHiddenSurface2,
		setState1
	);
	*(GameMode*)0xA8B238 = gameMode;  //恢复原有游戏模式

};

//***********************************************Command Functions************************************************


void MochiGame::SetCurrentPlayerAIControl(bool bCurrentPlayIsAIControl) { //true
	if (SessionClass::Instance.GameMode == GameMode::LAN || SessionClass::Instance.GameMode == GameMode::Internet) {
		MessageListClass::Instance.AddMessage(L"提示", 0, L"无法在联机模式开启", ColorScheme::Red, TextPrintType::DropShadow, FPSCounter::CurrentFrameRate * 1, false);
		return;
	}
	HouseClass* pHouse = HouseClass::CurrentPlayer;
	pHouse->IsHumanPlayer = /*pHouse->IsInPlayerControl =*/ !bCurrentPlayIsAIControl; //两个标志一起翻，AI 判断两端一致
	MochiEvent::SetHouseAIControlFlag(pHouse, true);  //设置静态缓存，记录翻转前的玩家状态
	if (!pHouse->IsHumanPlayer) {  //true 
		pHouse->IsHumanPlayer = false;
		pHouse->Production = pHouse->AutocreateAllowed = true;
		pHouse->IQLevel = 5;
		pHouse->IQLevel2 = 5;
		pHouse->AIDifficulty = AIDifficulty::Hard;


	}
	else {
		pHouse->Production = pHouse->AutocreateAllowed = false;
		pHouse->IQLevel = 0;
		pHouse->IQLevel2 = 0;
		pHouse->AIDifficulty = AIDifficulty::Normal;


	}
};

void MochiGame::ActiveAllSuperWeapon(HouseClass* pHouse) {
	for (int i = 0; i < pHouse->Supers.Count; i++) {
		SuperClass* super = pHouse->Supers[i];
		if (!super) {
			Debug::Log("super is zero\n");
			continue;
		}
		if (super->IsReady) {
			Debug::LogW(L"super Is Ready: %ls\n", super->Type->UIName);
			continue;
		}
		if (super->CanFire()) {
			Debug::LogW(L"super Can Fire: %ls\n", super->Type->UIName);
			continue;
		}
		//发送事件
		MochiEvent::SendActiveSuperWeaponEvent(pHouse, i);
	}
};

void MochiGame::RandomGenUnits(HouseClass* pHouse) {
	try {
		int count = MochiINI::PlayerBaseConfig->GetValueByKey<int>("GenCount", 10);
		for (int i = 0; i < count; i++) {
			auto RandomInfantryIDListStr = MochiINI::PlayerBaseConfig->GetValueByKey<std::string>("RandomInfantryID");
			std::vector<std::string> RandomInfantryIDList = MochiINI::Split(RandomInfantryIDListStr, ',');
			const char* id = RandomInfantryIDList[rand() % RandomInfantryIDList.size()].c_str();
			TechnoTypeClass* pTechnoTypeClass = TechnoTypeClass::Find(id);
			Debug::LogW(L"Generating unit: %S %ls\n", id, pTechnoTypeClass->UIName);
			MochiEvent::SendPlaceEvent(pHouse, id, DisplayClass::Instance.Display_ZoneCell);
		}
		for (int i = 0; i < count; i++) {
			auto RandomUnitIDListStr = MochiINI::PlayerBaseConfig->GetValueByKey<std::string>("RandomUnitID");
			std::vector<std::string> RandomUnitIDList = MochiINI::Split(RandomUnitIDListStr, ',');
			const char* id = RandomUnitIDList[rand() % RandomUnitIDList.size()].c_str();
			TechnoTypeClass* pTechnoTypeClass = TechnoTypeClass::Find(id);
			Debug::LogW(L"Generating unit: %S %ls\n", id, pTechnoTypeClass->UIName);
			MochiEvent::SendPlaceEvent(pHouse, id, DisplayClass::Instance.Display_ZoneCell);
		}
	}
	catch (...) {
		Debug::Log("Failed to generate units\n");
		return;
	}
};


void MochiGame::ChargeAllSuperWeapon(HouseClass* pHouse) {

	for (int i = 0;i < pHouse->Supers.Count; i++) {
		SuperClass* super = pHouse->Supers[i];
		if (!super) {

			Debug::Log("super is zero\n");
			continue;
		}
		int total = super->Type->RechargeTime;
		int remain = super->RechargeTimer.GetTimeLeft();

		float percent = (1.0f - (float)remain / total) * 100.0f;
		//Debug::Log("SuperWeapon: %ls IsReady: %ls CanFire: %ls  ChargePercent: %d \n",  super->Type->UIName,  super->IsReady ? L"true":L"false", super->CanFire()? L"true" : L"false",percent);

		if (super->IsReady) {
			continue;
		}
		if (super->CanFire()) {
			continue;
		}

		if ((int)percent == 100) {
			continue;
		}
		MochiEvent::SendSuperWeaponChargeEvent(pHouse, i);
	}
};


void MochiGame::LaunchSuperWeaponAtMouseLocation(HouseClass* pHouse, int index) {
	try {
		auto LaunchSuperWeaponListStr = MochiINI::PlayerBaseConfig->GetValueByKey<std::string>("LaunchSuperWeaponList");
		std::vector<std::string> LaunchSuperWeaponList = MochiINI::Split(LaunchSuperWeaponListStr, ',');
		SuperWeaponTypeClass* superWeaponType = SuperWeaponTypeClass::Find(LaunchSuperWeaponList[index].c_str());
		MochiEvent::SendSpecialPlaceEvent(pHouse, superWeaponType, DisplayClass::Instance.Display_ZoneCell);
	}
	catch (...) {
		Debug::Log("Failed to launch super weapon\n");
	}
}



//***********************************************************************
void MochiGame::InitNoCDMode() {
	if (!MochiCD::Instance.Count) {
		Debug::Log("No CD drives detected. Switching to NoCD mode.\n");
		MochiGame::bNoCD = true;
	}

	if (MochiGame::bNoCD) {
		Debug::Log("Optimizing list of CD drives for NoCD mode.\n");
		memset(MochiCD::Instance.Drives, -1, 26);

		char drv[] = "a:\\";
		for (int i = 0; i < 26; ++i) {
			drv[0] = 'a' + (i + 2) % 26;
			if (GetDriveTypeA(drv) == DRIVE_FIXED) {
				MochiCD::Instance.Drives[0] = (i + 2) % 26;
				MochiCD::Instance.Count = 1;
				break;
			}
		}
	}
}
void MochiGame::OnCmdLineParse(GeneralHook::CmdLineArgs args)
{
	MochiGame::InitNoCDMode();
}
;
