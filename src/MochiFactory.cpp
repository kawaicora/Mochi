#include "MochiFactory.h"


int MochiFactory::LiftForFactory(AbstractType t)
{
	switch (t)
	{
	case AbstractType::BuildingType: return 50;   // 建造厂
	case AbstractType::UnitType:     return 44;   // 战车工厂
	case AbstractType::InfantryType: return 34;   // 兵营
	case AbstractType::AircraftType: return 40;   // 机场
	default:                         return 40;
	}
}


bool MochiFactory::CompleteProdution(FactoryClass* pFactory) {
	if (!pFactory) {
		return false;
	}
	if (!pFactory->Owner) {
		return false;
	}

	if (pFactory->Owner->Available_Money() >= pFactory->Balance) {
		pFactory->Owner->TakeMoney(pFactory->Balance);
		pFactory->Production.Value = 54;
		pFactory->Balance = 0;
		pFactory->Production.HasChanged = 1;
		pFactory->IsDifferent = 1;
		pFactory->IsSuspended = 1;
		pFactory->Production.Step = Unsorted::CurrentFrame;
		CDTimerClass timer{};
		pFactory->Production.Timer = timer;
	}
	return true;
}