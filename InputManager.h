#pragma once

#ifndef INPUTMANAGER_H
#define INPUTMANAGER_H

#include <Arduino.h>

class InputManager {
public:
  char note;
  char trackCommand;
  int trackCommandArgument;
  char overlayCommand;
  InputManager();
  void UpdateInput(char rawInput);
  void ProcessFunctionClick(int input);
  void ProcessClick(int input);
  void EndFrame();

private:
  bool fnc[4];
  void ClearFunctions();
};

#endif
