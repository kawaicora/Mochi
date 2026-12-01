#include "MochiGame.h"
#include <EventData.h>
#include <MochiGraph.h>
#include <FPSCounter.h>
#include <websocket.h>
#include "MochiCD.h"
#include <MochiSystem.h>
#include <MochiFactory.h>
#include <MochiTechno.h>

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



void MochiGame::DrawPassengersOnSelectObject(bool bShowEnemyPassengers,bool justShowWithMCV)
{
	const int cameoWidth = 60;
	const int cameoHeight = 48;
	const int xSpace = 2;

	for (ObjectClass* obj : MochiGame::GetSelectedObjectList())
	{
		if (!obj) continue;

		// 阵营过滤
		if (obj->GetOwningHouse() != HouseClass::CurrentPlayer && !bShowEnemyPassengers)
			continue;

		TechnoClass* t = abstract_cast<TechnoClass*>(obj);
		if (!t) continue;

		PassengersClass& ps = t->Passengers;                 // +0x114
		if (ps.NumPassengers <= 0 || !ps.FirstPassenger) continue;

		// ---- 第一遍：数出"真正能画"的乘客（有类型且拿得到 cameo）----
		int drawable = 0;
		for (FootClass* p = ps.FirstPassenger; p;
			p = abstract_cast<FootClass*>(p->NextObject))
		{
			TechnoTypeClass* pType = p->GetTechnoType();
			if (pType && pType->GetCameo())
				++drawable;
		}
		if (drawable <= 0) continue;

		if (justShowWithMCV) { // 只绘制是否有基地车
			wchar_t buf[16];
			int len = swprintf(buf, 16, L"基地车");
			std::pair<Point2D, bool> result =
				TacticalClass::Instance->CoordsToClient(t->GetCoords());
			const int outlineSize = 1;
			if (!result.second) continue;
			for (FootClass* p = ps.FirstPassenger; p;
				p = abstract_cast<FootClass*>(p->NextObject))
			{
				if (MochiTechno::IsRealMCV(p)) { //有一个就行
					
					const int  tH = MochiTechno::ObjectPixelHeight(t);
					auto wanted = MochiGraph::GetTextDimensions(buf,result.first, false, 16, outlineSize, 0, "微软雅黑");
					Point2D pos{ wanted.X, wanted.Y - tH / 2 - 4 };
					MochiGraph::DrawTextA(buf,DSurface::Composite,pos,false,16,ColorStruct(255,0,0), outlineSize,ColorStruct(255,255,255),0, "微软雅黑");
					continue;
				}

			}
			continue;;  // 只绘制是否有基地车
		}
		//********************************************余下绘制所有东西*****************
		// ---- 屏幕坐标（每个物体每帧只算一次）----
		std::pair<Point2D, bool> result =
			TacticalClass::Instance->CoordsToClient(t->GetCoords());
		if (!result.second) continue;

		const int  tH = MochiTechno::ObjectPixelHeight(t);

		const int totalWidth = drawable * cameoWidth + (drawable - 1) * xSpace;

		// DrawSHP 的 Position 是图标中心：
		//   条带左端 = 中心 - 总宽/2；第一个图标中心 = 左端 + 半宽
		int x = result.first.X - totalWidth / 2 + cameoWidth / 2;
		const int y = result.first.Y - tH / 2 - cameoHeight / 2 - 4;

		RectangleStruct bounds = DSurface::ViewBounds;

		// ---- 第二遍：画 ----
		for (FootClass* p = ps.FirstPassenger; p;
			p = abstract_cast<FootClass*>(p->NextObject))
		{
			TechnoTypeClass* pType = p->GetTechnoType();
			if (!pType) continue;

			SHPStruct* cameo = pType->GetCameo();
			if (!cameo) continue;                    // 第一遍没算它，这里也不推进 x

			Point2D location{ x, y };

			DSurface::Composite->DrawSHP(
				FileSystem::CAMEO_PAL, cameo, 0,
				&location, &bounds,
				BlitterFlags(0xE00),
				0, 0, ZGradient::Ground,
				1000, 0, nullptr, 0, 0, 0);

			x += cameoWidth + xSpace;
		}
	}
}



void MochiGame::DrawFactoryProduction(FactoryClass* pFactory)
{
	if (!pFactory || !pFactory->Owner || !pFactory->Object) return;
	const int cameoWidth = 60;
	const int cameoHeight = 48;
	TechnoClass* pProduct = pFactory->Object;
	TechnoTypeClass* pProductType = pProduct->GetTechnoType();
	if (!pProductType) return;

	SHPStruct* cameo = pProductType->GetCameo();
	if (!cameo) return;

	const AbstractType abs = pProductType->WhatAmI();
	const bool         naval = pProductType->Naval;
	const bool         isBuildingProduct = (abs == AbstractType::BuildingType);

	for (BuildingClass* building : pFactory->Owner->Buildings)
	{
		if (!building || !building->Type) continue;

		// ① 用类型匹配（引擎同款），不要用 building->Factory
		if (building->Type->Factory != abs) continue;      // 这个建筑根本不能生产该类

		// ② 海军匹配：建筑类产品跳过（造海军船厂时，船厂本身是 Naval 而建造厂不是）
		if (!isBuildingProduct && building->Type->Naval != naval) continue;

		// ③ 只画主工厂，避免 2 个战车工厂都画
		if (!building->IsPrimaryFactory) continue;

		std::pair<Point2D, bool> result =
			TacticalClass::Instance->CoordsToClient(building->GetCoords());
		if (!result.second) continue;
		const int lift = MochiFactory::LiftForFactory(building->Type->Factory);
		Point2D location;
		location.X = result.first.X;
		location.Y = result.first.Y - lift - cameoHeight / 2 - 4;

		RectangleStruct bounds = DSurface::ViewBounds;
		DSurface::Composite->DrawSHP(
			FileSystem::CAMEO_PAL, cameo, 0, &location, &bounds,
			BlitterFlags(0xE00), 0, 0, ZGradient::Ground,
			1000, 0, nullptr, 0, 0, 0);
	}
}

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
	auto wantedA = MochiGraph::GetTextDimensions(bufA, false, 16, outlineSize, 0, "微软雅黑");
	auto wantedB = MochiGraph::GetTextDimensions(bufB, false, 16, outlineSize, 0, "微软雅黑");
	auto wantedC = MochiGraph::GetTextDimensions(bufC, false, 16, outlineSize, 0, "微软雅黑");
	auto wantedD = MochiGraph::GetTextDimensions(bufD, false, 16, outlineSize, 0, "微软雅黑");
	auto h = DSurface::Composite->GetHeight();
	auto w = DSurface::Composite->GetWidth();
	p.X = w - wantedA.Width - wantedB.Width - wantedC.Width - wantedD.Width;
	RectangleStruct rect = { p.X - 2, p.Y, wantedA.Width + wantedB.Width + wantedC.Width + wantedD.Width + 2, wantedD.Height };
	DSurface::Composite->FillRect(&rect, COLOR_BLACK);
	
	p.X = w - wantedA.Width - wantedB.Width - wantedC.Width- wantedD.Width;
	MochiGraph::DrawTextA(bufA, DSurface::Composite, p, false, 16, ColorStruct(255, 0, 128), outlineSize, ColorStruct(255,255,255), 0, "微软雅黑");
	p.X = w - wantedB.Width - wantedC.Width - wantedD.Width;
	MochiGraph::DrawTextA(bufB, DSurface::Composite, p, false, 16, ColorStruct(255, 0, 255), outlineSize, ColorStruct(255, 255, 255), 0, "微软雅黑");
	p.X = w - wantedC.Width - wantedD.Width;
	MochiGraph::DrawTextA(bufC, DSurface::Composite, p, false, 16, ColorStruct(255, 128, 0), outlineSize, ColorStruct(255, 255, 255), 0, "微软雅黑");
	p.X = w - wantedD.Width;
	MochiGraph::DrawTextA(bufD, DSurface::Composite, p, false, 16, ColorStruct(255, 0, 64), outlineSize, ColorStruct(255, 255, 255), 0, "微软雅黑");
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
