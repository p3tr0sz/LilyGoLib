/**
 * @file  step_store.h
 * @brief What survives a restart: the switch is in settings.json, the days are in steps.json. false: not written.
 */
#pragma once

#include "step_days.h"

class StepStore {
public:
    virtual KeptDays days() = 0;
    virtual bool save_days(const KeptDays &days) = 0;
    virtual bool save_switch(bool is_on) = 0;

protected:
    ~StepStore() = default;
};
