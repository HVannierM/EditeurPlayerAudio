#include <SFML/Graphics.hpp>
#include <iostream>
#include "WAVParser.h"
#include "WAVEditor.h"
#include "XAudio2Player.h"
#include "SFMLInterface.h"


int main()
{
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);

    system("chcp 65001 > nul");

    SFMLInterface Interface;
    Interface.StartDisplay();
    Interface.Update();
    return 0;
}