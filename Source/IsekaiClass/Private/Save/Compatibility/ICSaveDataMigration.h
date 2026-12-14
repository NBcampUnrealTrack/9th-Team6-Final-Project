// 이전 저장 구조와 아이템 ID를 현재 프로젝트에 맞게 정리합니다.
// 가방, 장비, 단축 슬롯처럼 같은 아이템을 가리키는 여러 기록에 일관된 변환을 적용합니다.

#pragma once
#include "World/State/ICWorldStateTypes.h"
namespace ICSaveDataMigration { void NormalizeInventoryIDs(FICWorldState& State); void NormalizeWeaponOnly(FICWorldState& State); }
