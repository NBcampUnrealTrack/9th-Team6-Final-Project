// 이름 입력용 가상 키보드에서 사용하는 키 하나의 표시와 선택을 처리합니다.
// 어떤 문자를 입력했는지 이름 조합 코드에 전달합니다.

#pragma once
#include "CoreMinimal.h"
#include "Components/Button.h"
#include "ICNameKeyButton.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FICNameKeyChosen,int32,Index);
UCLASS()
class ISEKAICLASS_API UICNameKeyButton : public UButton
{
    GENERATED_BODY()
public:
    UPROPERTY() int32 KeyIndex=0;
    UPROPERTY() FICNameKeyChosen OnKeyChosen;
    void BindKey() { OnClicked.AddUniqueDynamic(this,&ThisClass::Choose); }
private:
    UFUNCTION() void Choose() { OnKeyChosen.Broadcast(KeyIndex); }
};
