/*
  ==============================================================================

    CuelistAction.cpp
    Created: 3 Feb 2022 10:15:35pm
    Author:  No

  ==============================================================================
*/

#include "CuelistAction.h"
#include "../Cuelist/Cuelist.h"
#include "../../Brain.h"
#include "BKEngine.h"
#include "../../UserInputManager.h"
#include "../DataTransferManager/DataTransferManager.h"
#include "../Programmer/Programmer.h"

CuelistAction::CuelistAction(var params) :
    Action(params)
{
    actionType = (ActionType)(int)params.getProperty("actionType", CL_GO);
    cuelistId = nullptr;
    if (actionType != CL_GOALLLOADED) {
        useMainConductor = addBoolParameter("Use main conductor", "", false);
        cuelistId = addIntParameter("Cuelist ID", "Id oth the target cuelist", 0, 0);
    }
    if (actionType == CL_LOAD || actionType == CL_LOADANDGO) {
        cueId = addFloatParameter("Cue ID", "Insert here the id of the cue you want to load, -1 will prompt the cue choose window", -1, -1);
    }
    if (actionType == CL_CHASERSPEED) {
        maxSpeed = addFloatParameter("Max Speed", "Speed when your fader is up high", 600, 0);
    }
    if (actionType == CL_OFFTIME) {
        offTimeFrom = addFloatParameter("Off time min", "", 0,0 );
        offTimeTo = addFloatParameter("Off time max", "", 1,0);
    }
    if (actionType == CL_OFFTIME_FIXED) {
        offTimeFixed = addFloatParameter("Off time", "", 0,0);
    }
    if (actionType == CL_SPEED_FIXED) {
        fixedSpeed = addFloatParameter("Fixed speed", "Set at THIS speed !", 120, 0);
    }

    if (actionType == CL_SPEED_MULT || actionType == CL_SIZE_MULT) {
        multFrom = addFloatParameter("From", "Mult from value", 0, 0);
        multTo = addFloatParameter("To", "Mult from value", 1, 0);
    }

    if (actionType == CL_SPEED_MULT_FIXED || actionType == CL_SIZE_MULT_FIXED) {
        multFixed = addFloatParameter("Fixed value", "Set the multiplicator to this value", 1, 0);
    }
}

CuelistAction::~CuelistAction()
{
}

void CuelistAction::triggerInternal()
{
    int id = cuelistId->intValue();
    if (useMainConductor->boolValue()) {
        BKEngine* engine = (BKEngine*)Engine::mainEngine;
        id = engine->conductorCuelistId->intValue();
    }
    Cuelist * target = Brain::getInstance()->getCuelistById(id);
    if (target == nullptr) return;
}

void CuelistAction::setValueInternal(var value, String origin, int incrementIndex, bool isRelative) {
    if (actionType == CL_GOALLLOADED) {
        Brain::getInstance()->goAllLoadedCuelists();
        return;
    }
    int id = cuelistId->intValue();
    if (useMainConductor->boolValue()) {
        BKEngine* engine = (BKEngine*)Engine::mainEngine;
        id = engine->conductorCuelistId->intValue();
    }
    Cuelist* target = Brain::getInstance()->getCuelistById(id);
    if (target == nullptr) return;

    float val = value;
    bool incrementOk = incrementIndex == 0 || incrementIndex == validIncrementIndex;

    switch (actionType)
    {
    case CL_GO:
        if (val == 1) {
            target->userGo();
        }
        break;

    case CL_GOBACK:
        if (val == 1) {
            target->goBack();
        }
        break;

    case CL_GOINSTANT:
        if (val == 1) {
            target->userGo(0,0);
        }
        break;

    case CL_GOBACKINSTANT:
        if (val == 1) {
            target->goBack(0,0);
        }
        break;

    case CL_GORANDOM:
        if (val == 1) {
            target->goRandom();
        }
        break;

    case CL_OFF:
        if (val == 1) {
            target->off();
        }
        break;

    case CL_OFF_INSTANT:
        if (val == 1) {
            target->off(0,0);
        }
        break;

    case CL_TOGGLE:
        if (val == 1) {
            if (target->isCuelistOn->getValue()) {
                target->off();
            }
            else {
                target->userGo();
            }
        }
        break;

    case CL_LOAD:
        if (val == 1) {
            float targetCue = cueId->floatValue();
            if (targetCue == -1) {
                target->showLoad();
            }
            else {
                target->nextCueId->setValue(targetCue);
            }
        }
        break;

    case CL_LOADANDGO:
        if (val == 1) {
            float targetCue = cueId->floatValue();
            if (targetCue == -1) {
                target->showLoadAndGo();
            }
            else {
                target->nextCueId->setValue(targetCue);
                target->userGo();
            }
        }
        break;

    case CL_HTPLEVEL:
        if (isRelative) {
            target->nextHTPLevelController = origin;
            target->HTPLevel->setValue(target->HTPLevel->floatValue() + val);
        }
        else {
            if ((incrementOk && target->currentHTPLevelController == origin) || abs(target->HTPLevel->floatValue() - val) < 0.05) {
                target->nextHTPLevelController = origin;
                target->HTPLevel->setValue(val);
                validIncrementIndex = incrementIndex + 1;
            }
        }
        break;

    case CL_LTPLEVEL:
        if (isRelative) {
            target->nextLTPLevelController = origin;
            target->LTPLevel->setValue(target->LTPLevel->floatValue() + val);
        }
        else {
            if ((incrementOk && target->currentLTPLevelController == origin) || abs(target->LTPLevel->floatValue() - val) < 0.05) {
                target->nextLTPLevelController = origin;
                target->LTPLevel->setValue(val);
                validIncrementIndex = incrementIndex + 1;
            }
        }
        break;

    case CL_CHASERSPEED:
        if (isRelative) {
            target->chaserSpeed->setValue(target->chaserSpeed->floatValue() + (val * maxSpeed->floatValue()));
        }
        else {
            target->chaserSpeed->setValue(val* maxSpeed->floatValue());
        }
        break;

    case CL_SPEED_FIXED:
        if (val == 1) {
            target->chaserSpeed->setValue(fixedSpeed->floatValue());
        }
        break;

    case CL_FLASH:
        if (val == 1) {
            target->flash(true, false);
        }
        else {
            target->flash(false, false);
        }
        break;

    case CL_SWOP:
        if (val == 1) {
            target->flash(true, false, true);
        }
        else {
            target->flash(false, false);
        }
        break;

    case CL_FLASHTIMED:
        if (val == 1) {
            target->flash(true, true);
        }
        else {
            target->flash(false, true);
        }
        break;

    case CL_SWOPTIMED:
        if (val == 1) {
            target->flash(true, true, true);
        }
        else {
            target->flash(false, true);
        }
        break;

    case CL_FLASHLEVEL:
        if (isRelative) {
            target->nextFlashLevelController = origin;
            target->flashLevel->setValue(target->flashLevel->floatValue() + val);
        }
        else {
            if ((incrementOk && target->currentFlashLevelController == origin) || abs(target->flashLevel->floatValue() - val) < 0.05) {
                target->nextFlashLevelController = origin;
                target->flashLevel->setValue(val);
                validIncrementIndex = incrementIndex + 1;
            }
        }
        break;

    case CL_CHASERTAPTEMPO:
        if (val == 1) {
            target->tapTempo();
        }
        break;

    case CL_CROSSFADE:
        if (isRelative) {
            target->nextCrossFadeController = origin;
            target->crossFadeController->setValue(target->crossFadeController->floatValue() + val);
        }
        else {
            if ((incrementOk && target->currentCrossFadeController == origin) || abs(target->crossFadeController->floatValue() - val) < 0.05) {
                target->nextCrossFadeController = origin;
                target->crossFadeController->setValue(val);
                validIncrementIndex = incrementIndex + 1;
            }
        }
        break;

    case CL_UPFADE:
        if (isRelative) {
            target->nextUpFadeController = origin;
            target->upFadeController->setValue(target->upFadeController->floatValue() + val);
        }
        else {
            if ((incrementOk && target->currentUpFadeController == origin) || abs(target->upFadeController->floatValue() - val) < 0.05) {
                target->nextUpFadeController = origin;
                target->upFadeController->setValue(val);
                validIncrementIndex = incrementIndex + 1;
            }
        }
        break;

    case CL_DOWNFADE:
        if (isRelative) {
            target->nextDownFadeController = origin;
            target->downFadeController->setValue(target->downFadeController->floatValue() + val);
        }
        else {
            if ((incrementOk && target->currentDownFadeController == origin) || abs(target->downFadeController->floatValue() - val) < 0.05) {
                target->nextDownFadeController = origin;
                target->downFadeController->setValue(val);
                validIncrementIndex = incrementIndex + 1;
            }
        }
        break;


    case CL_LOADCONTENT:
        if (val == 1) {
            MessageManager::callAsync([target]() {target->loadContent(); });
        }
        break;

    case CL_LOADCONTENTWITHTRACKING:
        if (val == 1) {
            MessageManager::callAsync([target]() {target->loadContentWithTracking(); });
        }
        break;

    case CL_INSERTBEFORE:
        if (val == 1) {
            MessageManager::callAsync([target]() {
                target->insertProgCueBefore();
            });
        }
        break;

    case CL_INSERTAFTER:
        if (val == 1) {
            MessageManager::callAsync([target]() {
                target->insertProgCueAfter();
                });
        }
        break;

    case CL_TAKESELECTION:
        if (val == 1) {
            MessageManager::callAsync([target]() {
                target->takeSelection(nullptr);
                });
        }
        break;

    case CL_GO_ADD_TIMECODE:
        if (val == 1) {
            MessageManager::callAsync([target]() {
                target->userGo();
                if (target->cueA != nullptr) {
                    target->cueA->timecode.addWithCurrent();
                }
                });
        }
        break;

    case CL_GO_REPLACE_TIMECODE:
        if (val == 1) {
            MessageManager::callAsync([target]() {
                target->userGo();
                if (target->cueA != nullptr) {
                    target->cueA->timecode.replaceWithCurrent();
                }
                });
        }
        break;


    case CL_OFFTIME: 
        {
        float offTime = jmap(val, 0.f, 1.f, offTimeFrom->floatValue(), offTimeTo->floatValue());
        target->offFade->setValue(offTime);
        break;
        }

    case CL_OFFTIME_FIXED:
        target->offFade->setValue(offTimeFixed->floatValue());
        break;

    case CL_FLASH_PRESS:
        if (val == 1) {
            target->flash(true, false);
        }
        break;

    case CL_FLASH_RELEASE:
        if (val == 1) {
            target->flash(false, false);
        }
        break;

    case CL_SWOP_PRESS:
        if (val == 1) {
            target->flash(true, false, true);
        }
        break;

    case CL_SWOP_RELEASE:
        if (val == 1) {
            target->flash(false, false, true);
        }
        break;

    case CL_SPEED_MULT:
        target->speedMultiplier->setValue(jmap(val, 0.0f, 1.0f, multFrom->floatValue(), multTo->floatValue()));
        break;

    case CL_SIZE_MULT:
        target->sizeMultiplier->setValue(jmap(val, 0.0f, 1.0f, multFrom->floatValue(), multTo->floatValue()));
        break;

    case CL_SPEED_MULT_FIXED:
        if (val == 1) {
            target->speedMultiplier->setValue(multFixed->floatValue());
        }
        break;

    case CL_SIZE_MULT_FIXED:
        if (val == 1) {
            target->sizeMultiplier->setValue(multFixed->floatValue());
        }
        break;

    case CL_RECORD:
        if (val == 1) {
            Programmer* p = UserInputManager::getInstance()->getProgrammer(true);
            DataTransferManager::getInstance()->sourceType->setValueWithData("programmer");
            DataTransferManager::getInstance()->sourceId->setValue(p->id->floatValue());
            DataTransferManager::getInstance()->targetType->setValueWithData("cuelist");
            DataTransferManager::getInstance()->targetUserId->setValue(target->id->floatValue());
            DataTransferManager::getInstance()->cuelistCopyMode->setValueWithData("add");
            DataTransferManager::getInstance()->execute();
        }
        break;

    case CL_MERGE:
        if (val == 1) {
            Programmer* p = UserInputManager::getInstance()->getProgrammer(true);
            if (target->cueA != nullptr) {
                target->cueA->mergeContent(p);
            }
        }
        break;

    case CL_REPLACE:
        if (val == 1) {
            Programmer* p = UserInputManager::getInstance()->getProgrammer(true);
            if (target->cueA != nullptr) {
                target->cueA->replaceContent(p);
            }
        }
        break;

    case CL_TEMP_MERGE:
        if (val == 1) {
            Programmer* p = UserInputManager::getInstance()->getProgrammer(true);
            if (target->cueA != nullptr) {
                target->tempMergeProgrammer(p, false);
            }
        }
        break;

    case CL_TEMP_MERGE_TRACKED:
        if (val == 1) {
            Programmer* p = UserInputManager::getInstance()->getProgrammer(true);
            if (target->cueA != nullptr) {
                target->tempMergeProgrammer(p, true);
            }
        }
        break;

    }
}

void CuelistAction::onContainerParameterChangedInternal(Parameter* p)
{
    if (p == useMainConductor) updateDisplay();
}

void CuelistAction::updateDisplay()
{
    if (cuelistId != nullptr) cuelistId->hideInEditor = useMainConductor->boolValue();
    
    queuedNotifier.addMessage(new ContainerAsyncEvent(ContainerAsyncEvent::ControllableContainerNeedsRebuild, this));
}

var CuelistAction::getValue()
{
    float val = var();

    int id = cuelistId->intValue();
    if (useMainConductor->boolValue()) {
        BKEngine* engine = (BKEngine*)Engine::mainEngine;
        id = engine->conductorCuelistId->intValue();
    }
    Cuelist* target = Brain::getInstance()->getCuelistById(id);
    if (target == nullptr) return val;

    switch (actionType)
    {
    case CL_GO:
        break;

    case CL_GOBACK:
        break;

    case CL_GOINSTANT:
        break;

    case CL_GOBACKINSTANT:
        break;

    case CL_GORANDOM:
        break;

    case CL_OFF:
        break;

    case CL_TOGGLE:
        break;

    case CL_LOAD:
        break;

    case CL_LOADANDGO:
        break;

    case CL_HTPLEVEL:
        val = target->HTPLevel->floatValue();
        break;

    case CL_LTPLEVEL:
        val = target->LTPLevel->floatValue();
        break;

    case CL_CHASERSPEED:
        val = target->chaserSpeed->floatValue() / maxSpeed->floatValue();
        break;

    case CL_FLASH:
        break;

    case CL_SWOP:
        break;

    case CL_FLASHLEVEL:
        val = target->flashLevel->floatValue();
        break;

    case CL_CHASERTAPTEMPO:
        break;
    
    case CL_OFFTIME: 
        {
        float offTimeMin = offTimeFrom->floatValue();
        float offTimeMax = offTimeTo->floatValue();
        val = offTimeMin == offTimeMax ? 0.0f : jmap(target->offFade->floatValue(), offTimeMin, offTimeMax, 0.f, 1.f);
        }
        break;
    
    case CL_OFFTIME_FIXED:
        break;

    case CL_CROSSFADE:
        val = target->crossFadeController->floatValue();
        break;

    case CL_UPFADE:
        val = target->upFadeController->floatValue();
        break;

    case CL_DOWNFADE:
        val = target->downFadeController->floatValue();
        break;

    case CL_SIZE_MULT:
        val = jmap(target->sizeMultiplier->floatValue(), multFrom->floatValue(), multTo->floatValue(), 0.f, 1.f);
        break;

    case CL_SPEED_MULT:
        val = jmap(target->speedMultiplier->floatValue(), multFrom->floatValue(), multTo->floatValue(), 0.f, 1.f);
        break;


    }



    return val;
}
