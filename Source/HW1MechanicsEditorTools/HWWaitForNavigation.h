#pragma once

#include "Editor.h"
#include "Misc/AutomationTest.h"
#include "NavigationSystem.h"

class FHWWaitForNavigation : public IAutomationLatentCommand
{
public:
    explicit FHWWaitForNavigation(FAutomationTestBase* InTest) : Test(InTest) {}
    virtual bool Update() override
    {
        UWorld* World = GEditor->GetEditorWorldContext().World();
        UNavigationSystemV1* Nav = UNavigationSystemV1::GetCurrent(World);
        FNavLocation Projected;
        if (Nav && !Nav->IsNavigationBuildingLocked()
            && Nav->ProjectPointToNavigation(FVector(0, 1200, 110), Projected, FVector(200, 200, 300)))
        {
            return true;
        }
        if (FPlatformTime::Seconds() - Start > 20.0)
        {
            Test->AddError(TEXT("Level navigation did not become ready before Play"));
            return true;
        }
        return false;
    }
private:
    FAutomationTestBase* Test;
    double Start = FPlatformTime::Seconds();
};
