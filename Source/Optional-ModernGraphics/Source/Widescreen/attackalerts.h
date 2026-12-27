#pragma once
#include <windows.h>
void AttackAlertsInstall();
void AttackAlertsReset();
bool AttackAlertsInput(UINT,WPARAM,LPARAM);
void AttackAlertsDraw(BYTE*,int,bool);
void AttackAlertsClassicFrame();
