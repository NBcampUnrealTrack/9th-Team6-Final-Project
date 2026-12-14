// 이전 저장 파일의 펫 정보를 현재 펫 목록 형식에 맞춥니다.
// 삭제하거나 이름이 바뀐 펫 항목을 불러올 때 현행 데이터와 연결하는 경로입니다.

#pragma once
#include "CoreMinimal.h"
struct FICWorldState;
namespace ICPetRosterMigration { void Normalize(FICWorldState& World,double GameMinute); }
