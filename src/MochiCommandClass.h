#pragma once
#include <string>
#include <YRPP.h>
#include <MochiGame.h>
#include <RadarHook.h>
#include <MochiRadar.h>
#include <FPSCounter.h>
//需要启动时修复
class AIControlCommandClass: public CommandClass
{
public:
	//CommandClass
	virtual const char* GetName() const override
	{
		return "AIControl";
	}

	virtual const wchar_t* GetUIName() const override
	{
		return L"AI Control";
	}

	virtual const wchar_t* GetUICategory() const override
	{
		return L"Mochi开发选项";
	}

	virtual const wchar_t* GetUIDescription() const override
	{
		return L"切换AI或手动控制";
	}

	virtual void Execute(WWKey eInput) const override
	{

		MochiINI::PlayerBaseConfig =
			(MochiINI::Section*)MochiINI::INIReader.GetSection(
				"PlayerBaseConfig");

		if (!MochiINI::PlayerBaseConfig)
		{
			// 配置不存在时，创建 Section
			MochiINI::PlayerBaseConfig =
				&MochiINI::INIReader["PlayerBaseConfig"];
		}

		bool isAIControl =
			MochiINI::PlayerBaseConfig->GetValueByKey<bool>(
				"IsAIControl", false);
		isAIControl = !isAIControl;
		// 修改配置
		MochiINI::INIReader["PlayerBaseConfig"]
			["IsAIControl"].Raw =
			isAIControl ? "true" : "false";

		// 保存配置
		MochiINI::INIReader.SaveINI("mochi.ini");
		MochiGame::SetCurrentPlayerAIControl(isAIControl);

		if (!isAIControl) {
			MessageListClass::Instance.PrintMessage(L"玩家接管控制!", 300, ColorScheme::Green);
		}
		else {
			MessageListClass::Instance.PrintMessage(L"AI接管控制!", 300, ColorScheme::Green);
		}
		return;
	}
};

class InstantConstructionCommandClass : public CommandClass
{
public:
	//CommandClass
	virtual const char* GetName() const override
	{
		return "InstantConstruction";
	}

	virtual const wchar_t* GetUIName() const override
	{
		return L"Instant Construction";
	}

	virtual const wchar_t* GetUICategory() const override
	{
		return L"Mochi开发选项";
	}

	virtual const wchar_t* GetUIDescription() const override
	{
		return L"启用或者禁用瞬间建造";
	}

	virtual void Execute(WWKey eInput) const override
	{
		MochiINI::PlayerBaseConfig =
			(MochiINI::Section*)MochiINI::INIReader.GetSection(
				"PlayerBaseConfig");

		if (!MochiINI::PlayerBaseConfig)
		{
			// 配置不存在时，创建 Section
			MochiINI::PlayerBaseConfig =
				&MochiINI::INIReader["PlayerBaseConfig"];
		}

		bool isInstantConstruction =
			MochiINI::PlayerBaseConfig->GetValueByKey<bool>(
				"IsInstantConstruction", false);
		isInstantConstruction = !isInstantConstruction;
		// 修改配置
		MochiINI::INIReader["PlayerBaseConfig"]
			["IsInstantConstruction"].Raw =
			isInstantConstruction ? "true" : "false";

		// 保存配置
		MochiINI::INIReader.SaveINI("mochi.ini");
		wchar_t buf[100];
		wsprintfW(buf, L"瞬间建造%ls", isInstantConstruction ? L"已开启" : L"已关闭");
		MessageListClass::Instance.AddMessage(L"提示", 0, buf, ColorScheme::Red, TextPrintType::DropShadow, FPSCounter::CurrentFrameRate * 1, false);
		
		return;
	}
};

class ActiveAllSuperWeaponCommendClass : public CommandClass{
public:
	//CommandClass
	virtual const char* GetName() const override
	{
		return "ActiveAllSuperWeapon";
	}

	virtual const wchar_t* GetUIName() const override
	{
		return L"Active All SuperWeapon";
	}

	virtual const wchar_t* GetUICategory() const override
	{
		return L"Mochi开发选项";
	}

	virtual const wchar_t* GetUIDescription() const override
	{
		return L"启用所有超武";
	}

	virtual void Execute(WWKey eInput) const override
	{
		MochiINI::PlayerBaseConfig =
			(MochiINI::Section*)MochiINI::INIReader.GetSection(
				"PlayerBaseConfig");

		if (!MochiINI::PlayerBaseConfig)
		{
			// 配置不存在时，创建 Section
			MochiINI::PlayerBaseConfig =
				&MochiINI::INIReader["PlayerBaseConfig"];
		}

		bool isActivePlayerAllSuperWeapon =
			MochiINI::PlayerBaseConfig->GetValueByKey<bool>(
				"IsActivePlayerAllSuperWeapon", false);
		isActivePlayerAllSuperWeapon = !isActivePlayerAllSuperWeapon;
		// 修改配置
		MochiINI::INIReader["PlayerBaseConfig"]
			["IsActivePlayerAllSuperWeapon"].Raw =
			isActivePlayerAllSuperWeapon ? "true" : "false";

		// 保存配置
		MochiINI::INIReader.SaveINI("mochi.ini");
		wchar_t buf[100];
		wsprintfW(buf, L"%ls", isActivePlayerAllSuperWeapon ? L"已经启用所有超武" : L"已经恢复原先超武");
		MessageListClass::Instance.AddMessage(L"提示", 0, buf, ColorScheme::Red, TextPrintType::DropShadow, FPSCounter::CurrentFrameRate * 1, false);
		MochiEvent::SendActiveHouseAllSuperWeaponEvent(HouseClass::CurrentPlayer, isActivePlayerAllSuperWeapon);
		return;
	}
};
class AutoChargePlayerAllSuperweaponCommandClass : public CommandClass 
{
	//CommandClass
	virtual const char* GetName() const override
	{
		return "AutoChargePlayerAllSuperweapon";
	}

	virtual const wchar_t* GetUIName() const override
	{
		return L"Auto Charge Player All Superweapon";
	}

	virtual const wchar_t* GetUICategory() const override
	{
		return L"Mochi开发选项";
	}

	virtual const wchar_t* GetUIDescription() const override
	{
		return L"切换是否自动为玩家充能所有超武";
	}

	virtual void Execute(WWKey eInput) const override
	{
		MochiINI::PlayerBaseConfig =
			(MochiINI::Section*)MochiINI::INIReader.GetSection(
				"PlayerBaseConfig");

		if (!MochiINI::PlayerBaseConfig)
		{
			// 配置不存在时，创建 Section
			MochiINI::PlayerBaseConfig =
				&MochiINI::INIReader["PlayerBaseConfig"];
		}

		bool isAutoChargePlayerAllSuperweapon =
			MochiINI::PlayerBaseConfig->GetValueByKey<bool>(
				"IsAutoChargePlayerAllSuperweapon", false);
		isAutoChargePlayerAllSuperweapon = !isAutoChargePlayerAllSuperweapon;
		// 修改配置
		MochiINI::INIReader["PlayerBaseConfig"]
			["IsAutoChargePlayerAllSuperweapon"].Raw =
			isAutoChargePlayerAllSuperweapon ? "true" : "false";

		// 保存配置
		MochiINI::INIReader.SaveINI("mochi.ini");
		wchar_t buf[100];
		wsprintfW(buf, L"自动瞬间充能超武%ls", isAutoChargePlayerAllSuperweapon ? L"已开启" : L"已关闭");
		MessageListClass::Instance.AddMessage(L"提示", 0, buf, ColorScheme::Red, TextPrintType::DropShadow, FPSCounter::CurrentFrameRate * 1, false);
		return;
	}
};


class GiveMoneyCommandClass : public CommandClass
{
public:
	//CommandClass
	virtual const char* GetName() const override
	{
		return "GiveMoney";
	}

	virtual const wchar_t* GetUIName() const override
	{
		return L"Give Money";
	}

	virtual const wchar_t* GetUICategory() const override
	{
		return L"Mochi开发选项";
	}

	virtual const wchar_t* GetUIDescription() const override
	{
		return L"给玩家一定数量的金钱";
	}

	virtual void Execute(WWKey eInput) const override
	{
		MochiINI::PlayerBaseConfig =
			(MochiINI::Section*)MochiINI::INIReader.GetSection(
				"PlayerBaseConfig");

		if (!MochiINI::PlayerBaseConfig)
		{
			// 配置不存在时，创建 Section
			MochiINI::PlayerBaseConfig =
				&MochiINI::INIReader["PlayerBaseConfig"];
		}

		int money =
			MochiINI::PlayerBaseConfig->GetValueByKey(
				"GiveMoneyCount", 10000);
		wchar_t buf[100];
		wsprintfW(buf, L"获得金钱:%d", money);
		MessageListClass::Instance.AddMessage(L"提示", 0, buf, ColorScheme::Red, TextPrintType::DropShadow, FPSCounter::CurrentFrameRate * 1, false);
		MochiEvent::SendChangeMoneyEvent(HouseClass::CurrentPlayer, money);
		return;
	}
};

//需要启动时设置
class UnlockAllUnitCommandClass
	: public CommandClass
{
public:
	//CommandClass
	virtual const char* GetName() const override
	{
		return "UnlockAllUnit";
	}

	virtual const wchar_t* GetUIName() const override
	{
		return L"Unlock All Unit";
	}

	virtual const wchar_t* GetUICategory() const override
	{
		return L"Mochi开发选项";
	}

	virtual const wchar_t* GetUIDescription() const override
	{
		return L"解锁所有单位";
	}

	virtual void Execute(WWKey eInput) const override
	{
		MochiINI::PlayerBaseConfig =
			(MochiINI::Section*)MochiINI::INIReader.GetSection(
				"PlayerBaseConfig");

		if (!MochiINI::PlayerBaseConfig)
		{
			// 配置不存在时，创建 Section
			MochiINI::PlayerBaseConfig =
				&MochiINI::INIReader["PlayerBaseConfig"];
		}

		bool isUnlockAllTech =
			MochiINI::PlayerBaseConfig->GetValueByKey<bool>(
				"IsUnlockAllTech", false);
		isUnlockAllTech = !isUnlockAllTech;
		// 修改配置
		MochiINI::INIReader["PlayerBaseConfig"]
			["IsUnlockAllTech"].Raw =
			isUnlockAllTech ? "true" : "false";

		// 保存配置
		MochiINI::INIReader.SaveINI("mochi.ini");
		MochiEvent::SendUnlockAllTechEvent(HouseClass::CurrentPlayer, isUnlockAllTech);
	
		wchar_t buf[100];
		wsprintfW(buf, L"%ls",isUnlockAllTech? L"已解锁全部单位":L"已恢复原始状态");
		MessageListClass::Instance.AddMessage(L"提示", 0, buf, ColorScheme::Red, TextPrintType::DropShadow, FPSCounter::CurrentFrameRate * 1, false);
		return;
	}
};



class DrawGameObjectInfoCommandClass : public CommandClass
{
public:
	//CommandClass
	virtual const char* GetName() const override
	{
		return "DisplayUnitInfo";
	}

	virtual const wchar_t* GetUIName() const override
	{
		return L"Display Unit Info";
	}

	virtual const wchar_t* GetUICategory() const override
	{
		return L"Mochi开发选项";
	}

	virtual const wchar_t* GetUIDescription() const override
	{
		return L"显示单位信息开关 ";
	}

	virtual void Execute(WWKey eInput) const override
	{
	
		MochiINI::PlayerBaseConfig =
			(MochiINI::Section*)MochiINI::INIReader.GetSection(
				"PlayerBaseConfig");

		if (!MochiINI::PlayerBaseConfig)
		{
			// 配置不存在时，创建 Section
			MochiINI::PlayerBaseConfig =
				&MochiINI::INIReader["PlayerBaseConfig"];
		}

		bool isDrawGameObjectInfo =
			MochiINI::PlayerBaseConfig->GetValueByKey<bool>(
				"IsDrawGameObjectInfo", true);
		isDrawGameObjectInfo = !isDrawGameObjectInfo;
		// 修改配置
		MochiINI::INIReader["PlayerBaseConfig"]
			["IsDrawGameObjectInfo"].Raw =
			isDrawGameObjectInfo ? "true" : "false";

		// 保存配置
		MochiINI::INIReader.SaveINI("mochi.ini");
		wchar_t buf[100];
		wsprintfW(buf, L"%ls", isDrawGameObjectInfo ? L"显示所有单位信息" : L"隐藏所有单位信息");
		MessageListClass::Instance.AddMessage(L"提示", 0, buf, ColorScheme::Red, TextPrintType::DropShadow, FPSCounter::CurrentFrameRate * 1, false);
		return;
	}
};




class DrawHouseInfoCommandClass : public CommandClass
{
public:
	//CommandClass
	virtual const char* GetName() const override
	{
		return "DrawHouseInfo";
	}

	virtual const wchar_t* GetUIName() const override
	{
		return L"Draw House Info";
	}

	virtual const wchar_t* GetUICategory() const override
	{
		return L"Mochi开发选项";
	}

	virtual const wchar_t* GetUIDescription() const override
	{
		return L"绘制阵营信息开关 ";
	}

	virtual void Execute(WWKey eInput) const override
	{

		MochiINI::PlayerBaseConfig =
			(MochiINI::Section*)MochiINI::INIReader.GetSection(
				"PlayerBaseConfig");

		if (!MochiINI::PlayerBaseConfig)
		{
			// 配置不存在时，创建 Section
			MochiINI::PlayerBaseConfig =
				&MochiINI::INIReader["PlayerBaseConfig"];
		}

		bool isDrawHouseInfo =
			MochiINI::PlayerBaseConfig->GetValueByKey<bool>(
				"IsDrawHouseInfo", true);
		isDrawHouseInfo = !isDrawHouseInfo;
		// 修改配置
		MochiINI::INIReader["PlayerBaseConfig"]
			["IsDrawHouseInfo"].Raw =
			isDrawHouseInfo ? "true" : "false";

		// 保存配置
		MochiINI::INIReader.SaveINI("mochi.ini");
		wchar_t buf[100];
		wsprintfW(buf, L"%ls", isDrawHouseInfo ? L"显示阵营信息" : L"隐藏阵营信息");
		MessageListClass::Instance.AddMessage(L"提示", 0, buf, ColorScheme::Red, TextPrintType::DropShadow, FPSCounter::CurrentFrameRate * 1, false);
		return;
	}
};





class DrawBaseInfoCommandClass : public CommandClass
{
public:
	//CommandClass
	virtual const char* GetName() const override
	{
		return "DrawBaseInfo";
	}

	virtual const wchar_t* GetUIName() const override
	{
		return L"Draw Base Info";
	}

	virtual const wchar_t* GetUICategory() const override
	{
		return L"Mochi开发选项";
	}

	virtual const wchar_t* GetUIDescription() const override
	{
		return L"绘制顶部基础信息开关 ";
	}

	virtual void Execute(WWKey eInput) const override
	{

		MochiINI::PlayerBaseConfig =
			(MochiINI::Section*)MochiINI::INIReader.GetSection(
				"PlayerBaseConfig");

		if (!MochiINI::PlayerBaseConfig)
		{
			// 配置不存在时，创建 Section
			MochiINI::PlayerBaseConfig =
				&MochiINI::INIReader["PlayerBaseConfig"];
		}

		bool isDrawBaseInfo =
			MochiINI::PlayerBaseConfig->GetValueByKey<bool>(
				"IsDrawBaseInfo", true);
		isDrawBaseInfo = !isDrawBaseInfo;
		// 修改配置
		MochiINI::INIReader["PlayerBaseConfig"]
			["IsDrawBaseInfo"].Raw =
			isDrawBaseInfo ? "true" : "false";

		// 保存配置
		MochiINI::INIReader.SaveINI("mochi.ini");
		wchar_t buf[100];
		wsprintfW(buf, L"%ls", isDrawBaseInfo ? L"显示顶部基础信息" : L"隐藏顶部基础信息");
		MessageListClass::Instance.AddMessage(L"提示", 0, buf, ColorScheme::Red, TextPrintType::DropShadow, FPSCounter::CurrentFrameRate * 1, false);
		return;
	}
};

class DrawPassengersInfoCommansClass : public CommandClass {
public:
	virtual const char* GetName() const override
	{
		return " DrawPassengersInfo";
	}

	virtual const wchar_t* GetUIName() const override
	{
		return L" Draw Passengers Info";
	}

	virtual const wchar_t* GetUICategory() const override
	{
		return L"Mochi开发选项";
	}

	virtual const wchar_t* GetUIDescription() const override
	{
		return L"绘制载具内包含MCV信息开关 ";
	}

	virtual void Execute(WWKey eInput) const override
	{

		MochiINI::PlayerBaseConfig =
			(MochiINI::Section*)MochiINI::INIReader.GetSection(
				"PlayerBaseConfig");

		if (!MochiINI::PlayerBaseConfig)
		{
			// 配置不存在时，创建 Section
			MochiINI::PlayerBaseConfig =
				&MochiINI::INIReader["PlayerBaseConfig"];
		}

		bool isDrawPassengersInfo =
			MochiINI::PlayerBaseConfig->GetValueByKey<bool>(
				"IsDrawPassengersInfo", true);
		isDrawPassengersInfo = !isDrawPassengersInfo;
		// 修改配置
		MochiINI::INIReader["PlayerBaseConfig"]
			["IsDrawPassengersInfo"].Raw =
			isDrawPassengersInfo ? "true" : "false";

		// 保存配置
		MochiINI::INIReader.SaveINI("mochi.ini");
		wchar_t buf[100];
		wsprintfW(buf, L"%ls", isDrawPassengersInfo ? L"显示载具内包含MCV信息" : L"隐藏载具内包含MCV信息");
		MessageListClass::Instance.AddMessage(L"提示", 0, buf, ColorScheme::Red, TextPrintType::DropShadow, FPSCounter::CurrentFrameRate * 1, false);
		return;
	}
};


class LaunchSuperWeaponACommandClass : public CommandClass
{
public:
	//CommandClass
	virtual const char* GetName() const override
	{
		return "LaunchSuperWeaponA";
	}

	virtual const wchar_t* GetUIName() const override
	{
		return L"Launch Super Weapon A";
	}

	virtual const wchar_t* GetUICategory() const override
	{
		return L"Mochi开发选项";
	}

	virtual const wchar_t* GetUIDescription() const override
	{
		return L"Launch Super Weapon A Config  __Moshi.ini ";
	}

	virtual void Execute(WWKey eInput) const override
	{

		MochiGame::LaunchSuperWeaponAtMouseLocation(HouseClass::CurrentPlayer, 0);
		return;
	}
};

class LaunchSuperWeaponBCommandClass : public CommandClass
{
public:
	//CommandClass
	virtual const char* GetName() const override
	{
		return "LaunchSuperWeaponB";
	}

	virtual const wchar_t* GetUIName() const override
	{
		return L"Launch Super Weapon B";
	}

	virtual const wchar_t* GetUICategory() const override
	{
		return L"Mochi开发选项";
	}

	virtual const wchar_t* GetUIDescription() const override
	{
		return L"Launch Super Weapon C Config  __Moshi.ini ";
	}

	virtual void Execute(WWKey eInput) const override
	{

		MochiGame::LaunchSuperWeaponAtMouseLocation(HouseClass::CurrentPlayer, 1);
		return;
	}
};
class LaunchSuperWeaponCCommandClass : public CommandClass
{
public:
	//CommandClass
	virtual const char* GetName() const override
	{
		return "LaunchSuperWeaponC";
	}

	virtual const wchar_t* GetUIName() const override
	{
		return L"Launch Super Weapon C";
	}

	virtual const wchar_t* GetUICategory() const override
	{
		return L"Mochi开发选项";
	}

	virtual const wchar_t* GetUIDescription() const override
	{
		return L"Launch Super Weapon C  Config  __Moshi.ini ";
	}

	virtual void Execute(WWKey eInput) const override
	{

		MochiGame::LaunchSuperWeaponAtMouseLocation(HouseClass::CurrentPlayer, 2);
		return;
	}
};


class LaunchSuperWeaponDCommandClass : public CommandClass
{
public:
	//CommandClass
	virtual const char* GetName() const override
	{
		return "LaunchSuperWeaponD";
	}

	virtual const wchar_t* GetUIName() const override
	{
		return L"Launch Super Weapon D";
	}

	virtual const wchar_t* GetUICategory() const override
	{
		return L"Mochi开发选项";
	}

	virtual const wchar_t* GetUIDescription() const override
	{
		return L"Launch Super Weapon D Config  __Moshi.ini ";
	}

	virtual void Execute(WWKey eInput) const override
	{
		MochiGame::LaunchSuperWeaponAtMouseLocation(HouseClass::CurrentPlayer, 3);
		return;
	}
};




class MoveCommandClass : public CommandClass
{
public:
	virtual const char* GetName() const override
	{
		return "Move";
	}

	virtual const wchar_t* GetUIName() const override
	{
		return L"Move";
	}

	virtual const wchar_t* GetUICategory() const override
	{
		return L"Mochi开发选项";
	}

	virtual const wchar_t* GetUIDescription() const override
	{
		return L"移动命令";
	}

	virtual void Execute(WWKey eInput) const override
	{
		std::vector<ObjectClass*> ObjList = MochiGame::GetSelectedObjectList();
		for (ObjectClass* obj : ObjList) {
			MochiEvent::SendMoveEvent(obj, DisplayClass::Display_ZoneCell);
		}
		
		return;
	}
};

class AttackCommandClass : public CommandClass
{
public:
	virtual const char* GetName() const override
	{
		return "Attack";
	}

	virtual const wchar_t* GetUIName() const override
	{
		return L"Attack";
	}

	virtual const wchar_t* GetUICategory() const override
	{
		return L"Mochi开发选项";
	}

	virtual const wchar_t* GetUIDescription() const override
	{
		return L"攻击命令";
	}

	virtual void Execute(WWKey eInput) const override
	{
		std::vector<ObjectClass*> ObjList = MochiGame::GetSelectedObjectList();
		for (ObjectClass* obj : ObjList) {
			MochiEvent::SendAttackEvent(obj, DisplayClass::Display_ZoneCell);
		}

		return;
	}
};

//************************************Bad Function, Use With Caution!************************************



class GenUnitCommandClass : public CommandClass
{
public:
	//CommandClass
	virtual const char* GetName() const override
	{
		return "GenUnit";
	}

	virtual const wchar_t* GetUIName() const override
	{
		return L"Gen Unit";
	}

	virtual const wchar_t* GetUICategory() const override
	{
		return L"Mochi开发选项";
	}

	virtual const wchar_t* GetUIDescription() const override
	{
		return L"刷单位";
	}

	virtual void Execute(WWKey eInput) const override
	{

		MochiGame::RandomGenUnits(HouseClass::CurrentPlayer);
		return;
	}
};

class TestCommandClass
	: public CommandClass
{
public:
	//CommandClass
	virtual const char* GetName() const override
	{
		return "Test";
	}

	virtual const wchar_t* GetUIName() const override
	{
		return L"Test";
	}

	virtual const wchar_t* GetUICategory() const override
	{
		return L"Mochi开发选项";
	}

	virtual const wchar_t* GetUIDescription() const override
	{
		return L"一些测试";
	}

	virtual void Execute(WWKey eInput) const override
	{

		MochiGame::SendMessageEx((wchar_t*)L"你好 我的朋友 你太棒了", false);
		MochiRadar::PlayMovieInSidebar("PRE.BIK",true);
		return;
	}
};


template <typename T>
void MakeCommand() {
	T* command = GameCreate<T>();
	CommandClass::Array.AddItem(command);
};
