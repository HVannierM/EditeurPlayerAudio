#include "SFMLInterface.h"

#include <chrono>
#include <thread>
#include <iostream>
#include <string>
#include <limits>
#include <sstream>
#include <iomanip>
#include <conio.h>

#pragma execution_character_set("utf-8")

struct InterfaceThreadArg
{
    SFMLInterface *self;
    std::filesystem::path filePath;
};

SFMLInterface::SFMLInterface() : TimeInfo(*mFont), TrackInfo(*mFont), mPanLeftIcon(*mFont), mPanRightIcon(*mFont), mPanValueText(*mFont)
{
    mFont = new sf::Font();
    try
    {
        *mFont = sf::Font("../resources/arial.TTF");
    }
    catch (...)
    {
    }

    TimeInfo.setFont(*mFont);
    TimeInfo.setCharacterSize(18);
    TimeInfo.setPosition({520.f, 48.f});
    TimeInfo.setString("00:00 / 00:00");
    TimeInfo.setFillColor(sf::Color::Black);

    TrackInfo.setFont(*mFont);
    TrackInfo.setCharacterSize(18);
    TrackInfo.setPosition({ 520.f, 28.f });
    TrackInfo.setString("No Track");
    TrackInfo.setFillColor(sf::Color::Black);

	//Panoramisation
    mPanLeftIcon.setFont(*mFont);
    mPanLeftIcon.setCharacterSize(14);
    mPanLeftIcon.setString("<");
    mPanLeftIcon.setFillColor(sf::Color::Black);
    mPanLeftIcon.setPosition({430.f, 37.f});

    mPanRightIcon.setFont(*mFont);
    mPanRightIcon.setCharacterSize(14);
    mPanRightIcon.setString(">");
    mPanRightIcon.setFillColor(sf::Color::Black);
    mPanRightIcon.setPosition({477.f, 37.f });

    mPanValueText.setFont(*mFont);
    mPanValueText.setCharacterSize(14);
    mPanValueText.setFillColor(sf::Color::Black);
    mPanValueText.setPosition({430.f, 10.f});
    {
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2) << mPan;
        mPanValueText.setString(std::string("Pan: ") + oss.str());
    }

    mFileSelect = new FileSelect(*mFont, std::filesystem::current_path());
    mDrawables.push_back(mFileSelect);

    mEditor = new WAVEditor();

    // Selector
    mSelectorInterface.setSize(sf::Vector2f(216, 715));
    mSelectorInterface.setPosition(sf::Vector2f(2, 3));
    mSelectorInterface.setFillColor(sf::Color(119, 119, 119));
    mSelectorInterface.setOutlineColor(sf::Color(0, 0, 0));
    mSelectorInterface.setOutlineThickness(3.0f);

    // Button
    mButtonInterface.setSize(sf::Vector2f(1057, 100));
    mButtonInterface.setPosition(sf::Vector2f(221, 3));
    mButtonInterface.setFillColor(sf::Color(119, 119, 119));
    mButtonInterface.setOutlineColor(sf::Color(0, 0, 0));
    mButtonInterface.setOutlineThickness(3.0f);

    // Vu-Métre
    mVuMetreInterface.setSize(sf::Vector2f(1057, 120));
    mVuMetreInterface.setPosition(sf::Vector2f(221, 597));
    mVuMetreInterface.setFillColor(sf::Color(119, 119, 119));
    mVuMetreInterface.setOutlineColor(sf::Color(0, 0, 0));
    mVuMetreInterface.setOutlineThickness(3.0f);

    // initialize play/stop buttons
    mStopButton.setRadius(20.f);
    mStopButton.setFillColor(sf::Color(200, 100, 100));
    mStopButton.setPosition({250.f, 28.f});

    mPlayButton.setRadius(20.f);
    mPlayButton.setFillColor(sf::Color(100, 200, 100));
    mPlayButton.setPosition({300.f, 28.f});

    mRestartButton.setRadius(20.f);
    mRestartButton.setFillColor(sf::Color(255, 255, 255));
    mRestartButton.setPosition({350.f, 28.f});

    // initialize pan buttons
    mPanLeftButton.setRadius(16.f);
    mPanLeftButton.setFillColor(sf::Color(150, 150, 255));
    mPanLeftButton.setPosition({420.f, 30.f});

    mPanRightButton.setRadius(16.f);
    mPanRightButton.setFillColor(sf::Color(150, 255, 150));
    mPanRightButton.setPosition({465.f, 30.f});

    mDrawables.push_back(&mPlayButton);
    mDrawables.push_back(&mStopButton);
    mDrawables.push_back(&mRestartButton);
    mDrawables.push_back(&mPanLeftButton);
    mDrawables.push_back(&mPanRightButton);
    mDrawables.push_back(&mPanLeftIcon);
    mDrawables.push_back(&mPanRightIcon);
    mDrawables.push_back(&mPanValueText);
    mDrawables.push_back(&TimeInfo);
    mDrawables.push_back(&TrackInfo);
}

SFMLInterface::~SFMLInterface()
{
    if (mFileSelect)
    {
        delete mFileSelect;
        mFileSelect = nullptr;
    }
    if (mFont)
    {
        delete mFont;
        mFont = nullptr;
    }
    if (mEditor)
    {
        delete mEditor;
        mEditor = nullptr;
    }
}

void SFMLInterface::StartDisplay()
{
    mWindow.create(sf::VideoMode({static_cast<unsigned int>(mWindowWidth), static_cast<unsigned int>(mWindowHeight)}), "Editor");
}

static std::string FormatTime(int seconds)
{
    if (seconds < 0)
        seconds = 0;
    int m = seconds / 60;
    int s = seconds % 60;
    std::ostringstream oss;
    oss << std::setfill('0') << std::setw(2) << m << ":" << std::setfill('0') << std::setw(2) << s;
    return oss.str();
}

void SFMLInterface::Update()
{
    while (mWindow.isOpen())
    {
        while (const std::optional event = mWindow.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
                mWindow.close();
            else if (event->is<sf::Event::KeyPressed>())
            {
                const auto *kp = event->getIf<sf::Event::KeyPressed>();
                if (kp)
                {
                    if (kp->code == sf::Keyboard::Key::Escape)
                    {
                        mWindow.close();
                    }
                }
            }
            for (auto d : mDrawables)
            {
                if (auto fs = dynamic_cast<FileSelect *>(d))
                {
                    fs->handleEvent(*event, mWindow);
                }
            }
            if (event->is<sf::Event::MouseMoved>())
            {
                const auto *mm = event->getIf<sf::Event::MouseMoved>();
            }
            else if (event->is<sf::Event::MouseButtonPressed>())
            {
                const auto *mb = event->getIf<sf::Event::MouseButtonPressed>();
                if (mb && mb->button == sf::Mouse::Button::Left)
                {
                    sf::Vector2f mpos = mWindow.mapPixelToCoords(mb->position);
                    if (mPlayButton.getGlobalBounds().contains(mpos))
                    {
                        if (mEditor)
                        {
                            mEditor->play();
                            auto [elapsedtime, totallenght] = mEditor->GetPlayer()->GetTimeInfo();
                            mDisplayElapsedSeconds = elapsedtime;
                            mTotalLenght = totallenght;
                            mStart = std::chrono::steady_clock::now();
                            mEnd = mStart;
                            mIsPlaying = true;
                        }
                    }
                    else if (mStopButton.getGlobalBounds().contains(mpos))
                    {
                        if (mEditor)
                        {
                            mEditor->stop();
                            // capture current elapsed from player
                            auto [elapsedtime, totallenght] = mEditor->GetPlayer()->GetTimeInfo();
                            mDisplayElapsedSeconds = elapsedtime;
                            mEnd = std::chrono::steady_clock::now();
                            mIsPlaying = false;
                        }
                    }
                    else if (mRestartButton.getGlobalBounds().contains(mpos))
                    {
                        if (mEditor)
                        {
                            mEditor->stop();
                            mEditor->GetPlayer()->SetRestartFlag(true);
                            mEditor->play();
                            mStart = std::chrono::steady_clock::now();
                            mDisplayElapsedSeconds = 0;
                            mIsPlaying = true;
                        }
                    }
                    else if (mPanLeftButton.getGlobalBounds().contains(mpos))
                    {
                        // Left
                        mPan -= mPanStep;
                        if (mPan < -1.0f) mPan = -1.0f;
                        if (mEditor && mEditor->GetPlayer())
                        {
                            mEditor->GetPlayer()->Panoramisation(mPan);
                        }
                    }
                    else if (mPanRightButton.getGlobalBounds().contains(mpos))
                    {
                        // Right
                        mPan += mPanStep;
                        if (mPan > 1.0f) mPan = 1.0f;
                        if (mEditor && mEditor->GetPlayer())
                        {
                            mEditor->GetPlayer()->Panoramisation(mPan);
                        }
                    }
                }
            }
        }

        mWindow.clear(sf::Color(119, 119, 119));
        Draw();

        // Visu
        if (mEditor && mEditor->GetPlayer())
        {
            float level = mEditor->GetPlayer()->ComputeLevel(60);
            if (level < 0.f)
                level = 0.f;
            if (level > 1.f)
                level = 1.f;

            int barHeight = 60;
            int paddingLeft = 250;
            int paddingright = 30;
            float width = static_cast<float>(mWindow.getSize().x) - (paddingLeft + paddingright);
            float filled = level * width;

            sf::RectangleShape bg(sf::Vector2f(width, static_cast<float>(barHeight)));
            bg.setPosition(sf::Vector2f(static_cast<float>(paddingLeft), static_cast<float>(mWindow.getSize().y - barHeight - paddingright)));
            bg.setFillColor(sf::Color(40, 40, 40, 200));

            sf::RectangleShape fg(sf::Vector2f(filled, static_cast<float>(barHeight)));
            fg.setPosition(sf::Vector2f(static_cast<float>(paddingLeft), static_cast<float>(mWindow.getSize().y - barHeight - paddingright)));

            sf::Color col;
            if (level > 0.75f)
                col = sf::Color::Red;
            else if (level > 0.45f)
                col = sf::Color(255, 165, 0);
            else
                col = sf::Color::Green;
            fg.setFillColor(col);

            mWindow.draw(bg);
            mWindow.draw(fg);

            if (mEditor->GetPlayer()->IsPlaying())
            {
                auto now = std::chrono::steady_clock::now();
                auto diff = std::chrono::duration_cast<std::chrono::seconds>(now - mStart).count();
                int display = mDisplayElapsedSeconds + static_cast<int>(diff);
                if (mTotalLenght > 0 && display > mTotalLenght)
                    display = mTotalLenght;
                std::string text = FormatTime(display) + " / " + FormatTime(mTotalLenght);
                TimeInfo.setString(text);
            }
            else
            {
                std::string text = FormatTime(mDisplayElapsedSeconds) + " / " + FormatTime(mTotalLenght);
                TimeInfo.setString(text);
            }
        }

        // update panoramisation text
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2) << mPan;
            mPanValueText.setString(std::string("Pan: ") + oss.str());
        }

        mWindow.display();

        if (mFileSelect)
        {
            auto sel = mFileSelect->getSelected();
            if (!sel.empty())
            {
                {
                    auto res = mEditor->openFile(sel);
                    if (res == WAVEditor::OpenResult::Failed) {
                        std::cout << "Failed to open WAV in editor: " << sel.string() << std::endl;
                        delete mEditor;
                        mEditor = nullptr;
                    }
                    else if (res == WAVEditor::OpenResult::Parsed)
                    {
                        mDrawables.push_back(&mEditor->GetWave());
                        if (mEditor->GetPlayer())
                        {
                            auto [elapsedtime, totallenght] = mEditor->GetPlayer()->GetTimeInfo();
                            mDisplayElapsedSeconds = elapsedtime;
                            mTotalLenght = totallenght;
                            TimeInfo.setString(FormatTime(mDisplayElapsedSeconds) + " / " + FormatTime(mTotalLenght));
                            TrackInfo.setString(sel.filename().string());

                            mEditor->GetPlayer()->Panoramisation(mPan);
                        }
                        mFileSelect->setDirectory(sel.parent_path());
                        mFileSelect->clearSelection();

                        InterfaceThreadArg* arg = new InterfaceThreadArg();
                        arg->self = this;
                        arg->filePath = sel;
                        mEditorThread = CreateThread(nullptr, 0, EditorThreadProc, arg, 0, &mEditorThreadId);
                    }
                    else if (res == WAVEditor::OpenResult::AlreadyOpen)
                    {
                    }
                    mFileSelect->setDirectory(sel.parent_path());
                    mFileSelect->clearSelection();
                }
            }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
    if (!mWindow.isOpen())
    {
        mEditor->stop();
        delete mEditor;
        mEditor = nullptr;
    }
}

void SFMLInterface::Draw()
{
    mWindow.draw(mSelectorInterface);
    mWindow.draw(mButtonInterface);
    mWindow.draw(mVuMetreInterface);

    for (auto d : mDrawables)
    {
        if (d)
            mWindow.draw(*d);
    }
}

DWORD __stdcall SFMLInterface::EditorThreadProc(LPVOID lpParam)
{
    // Editor
    InterfaceThreadArg *arg = reinterpret_cast<InterfaceThreadArg *>(lpParam);
    if (!arg)
        return 1;
    SFMLInterface *self = arg->self;
    std::filesystem::path filePathOfThisThread = arg->filePath;
    delete arg;

    self->clearScreen();

    self->printHeader();
    std::cout << GREEN << "Bienvenue dans l'éditeur de paramètres audio!\n"
              << RESET;
    std::cout << DIM << "Sélectionnez une fonction et entrez les paramètres.\n"
              << RESET;
    std::cout << YELLOW << "Fichier ouvert: " << filePathOfThisThread << "\n"
              << RESET;

    std::string command;
    while (true)
    {
        self->printMenu();
        std::cout << "\n"
                  << BOLD << BLUE << "editor" << RESET << MAGENTA << " ➜ " << RESET;
        command.clear();

        std::cout.flush();
        std::string line;
        while (true)
        {
            if (self->mFileSelect)
            {
                auto sel = self->mFileSelect->getSelected();
                if (!sel.empty() && sel != filePathOfThisThread)
                {
                    return 0;
                }
            }

            // Non-blocking check for input
            if (_kbhit())
            {
                if (!std::getline(std::cin, line))
                {
                    return 0;
                }
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }

        command = line;
        if (command.empty())
            continue;

        if (command == "1" || command == "cut")
        {
            self->handleCut();
        }
        else if (command == "2" || command == "copy")
        {
            self->handleCopy();
        }
        else if (command == "3" || command == "paste")
        {
            self->handlePaste();
        }
        else if (command == "4" || command == "mute")
        {
            self->handleMute();
        }
        else if (command == "5" || command == "Amplify")
        {
            self->handleAmplify();
        }
        else if (command == "6" || command == "fade in" || command == "fadein")
        {
            self->handleFadeIn();
        }
        else if (command == "7" || command == "fade out" || command == "fadeout")
        {
            self->handleFadeOut();
        }
        else if (command == "8" || command == "normalize")
        {
            self->handleNormalize();
        }
        else if (command == "9" || command == "reverse")
        {
            self->handleReverse();
        }
        else if (command == "10" || command == "speed")
        {
            self->handleSpeed();
        }
        else if (command == "11" || command == "mix")
        {
            self->handleMix();
        }
        else if (command == "12" || command == "echo")
        {
            self->handleEcho();
        }
        else if (command == "13" || command == "save")
        {
            self->handleSave();
        }

        else if (command == "history")
        {
            self->showHistory();
        }
        else if (command == "clear")
        {
            self->clearScreen();
            self->printHeader();
        }
        else if (command == "help")
        {
            continue;
        }
        else if (command == "quit" || command == "exit")
        {
            std::cout << CYAN << "\n╔════════════════════════════════════╗\n";
            std::cout << "║  Merci d'avoir utilisé l'éditeur!  ║\n";
            std::cout << "╚════════════════════════════════════╝\n"
                      << RESET;
            break;
        }
        else
        {
            std::cout << RED << "✗ Commande inconnue: '" << command << "'\n"
                      << RESET;
        }
    }

    return 0;
}

void SFMLInterface::clearScreen()
{
    system("cls");
}

void SFMLInterface::printHeader()
{
    std::cout << CYAN << BOLD;
    std::cout << "╔═══════════════════════════════════════════════════════════╗\n";
    std::cout << "║        🎵  ÉDITEUR DE SON - PARAMÈTRES ICI  🎵            ║\n";
    std::cout << "╚═══════════════════════════════════════════════════════════╝\n";
    std::cout << RESET << "\n";
}

void SFMLInterface::printMenu()
{
    std::cout << BOLD << MAGENTA << "\n┌─── Fonctions Disponibles ───────────────────────────────┐\n"
              << RESET;
    std::cout << "│ " << CYAN << "1." << RESET << " Cut       " << DIM << "- Couper une section audio\n"
              << RESET;
    std::cout << "│ " << CYAN << "2." << RESET << " Copy      " << DIM << "- Copier une section audio\n"
              << RESET;
    std::cout << "│ " << CYAN << "3." << RESET << " Paste     " << DIM << "- Coller à une position\n"
              << RESET;
    std::cout << "│ " << CYAN << "4." << RESET << " Mute   " << DIM << "- Supression de l'audio d'une section\n"
        << RESET;
    std::cout << "│ " << CYAN << "5." << RESET << " Amplify   " << DIM << "- Amplication de l'audio d'une section\n"
        << RESET;
    std::cout << "│ " << CYAN << "6." << RESET << " Fade In   " << DIM << "- Fondu d'entrée\n"
              << RESET;
    std::cout << "│ " << CYAN << "7." << RESET << " Fade Out  " << DIM << "- Fondu de sortie\n"
              << RESET;
    std::cout << "│ " << CYAN << "8." << RESET << " Normalize " << DIM << "- Normaliser le volume\n"
              << RESET;
    std::cout << "│ " << CYAN << "9." << RESET << " Reverse   " << DIM << "- Inverser l'audio\n"
              << RESET;
    std::cout << "│ " << CYAN << "10." << RESET << " Speed     " << DIM << "- Modifier la vitesse\n"
              << RESET;
    std::cout << "│ " << CYAN << "11." << RESET << " Mix   " << DIM << "- Mixer avec un autre fichier WAV\n"
              << RESET;
    std::cout << "│ " << CYAN << "12." << RESET << " Echo     " << DIM << "- Ajouter un écho\n"
              << RESET;
    std::cout << "│ " << CYAN << "13." << RESET << " Save   " << DIM << "- Sauvegarde votre audio\n"
              << RESET;

    std::cout << BOLD << MAGENTA << "└──────────────────────────────────────────────────────────┘\n"
              << RESET;
    std::cout << "\n"
              << CYAN << "Autres: " << RESET << "history | clear | help | quit\n";
}

float SFMLInterface::getFloatInput(const std::string &prompt)
{
    float value;
    while (true)
    {
        std::cout << YELLOW << "  ➤ " << RESET << prompt << ": ";
        if (std::cin >> value)
        {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }
        else
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << RED << "  ✗ Entrée invalide. Veuillez entrer un nombre.\n"
                      << RESET;
        }
    }
}

int SFMLInterface::getIntInput(const std::string &prompt)
{
    int value;
    while (true)
    {
        std::cout << YELLOW << "  ➤ " << RESET << prompt << ": ";
        if (std::cin >> value)
        {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }
        else
        {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << RED << "  ✗ Entrée invalide. Veuillez entrer un entier.\n"
                      << RESET;
        }
    }
}

void SFMLInterface::handleCut()
{
    std::cout << "\n"
              << BOLD << GREEN << "┌─ CUT ─────────────────────────────────────────┐\n"
              << RESET;
    float start = getFloatInput("Temps de début (secondes)");
    float end = getFloatInput("Temps de fin (secondes)");

    mEditor->cut(start, end);
    mEditor->GenerateWave(mEditor->GetWave());

    std::ostringstream params;
    params << std::fixed << std::setprecision(2) << start << "s → " << end << "s";
    operations.push_back({"Cut", params.str()});

    std::cout << GREEN << "  ✓ Section coupée: " << params.str() << "\n"
              << RESET;
    std::cout << BOLD << GREEN << "└───────────────────────────────────────────────┘\n"
              << RESET;
}

void SFMLInterface::handleCopy()
{
    std::cout << "\n"
              << BOLD << GREEN << "┌─ COPY ────────────────────────────────────────┐\n"
              << RESET;
    float start = getFloatInput("Temps de début (secondes)");
    float end = getFloatInput("Temps de fin (secondes)");

    mEditor->copy(start, end);
    mEditor->GenerateWave(mEditor->GetWave());

    std::ostringstream params;
    params << std::fixed << std::setprecision(2) << start << "s → " << end << "s";
    operations.push_back({"Copy", params.str()});

    std::cout << GREEN << "  ✓ Section copiée: " << params.str() << "\n"
              << RESET;
    std::cout << BOLD << GREEN << "└───────────────────────────────────────────────┘\n"
              << RESET;
}

void SFMLInterface::handlePaste()
{
    std::cout << "\n"
              << BOLD << GREEN << "┌─ PASTE ───────────────────────────────────────┐\n"
              << RESET;
    float position = getFloatInput("Position de collage (secondes)");

    mEditor->paste(position);
    mEditor->GenerateWave(mEditor->GetWave());

    std::ostringstream params;
    params << std::fixed << std::setprecision(2) << "à " << position << "s";
    operations.push_back({"Paste", params.str()});

    std::cout << GREEN << "  ✓ Collé à: " << params.str() << "\n"
              << RESET;
    std::cout << BOLD << GREEN << "└───────────────────────────────────────────────┘\n"
              << RESET;
}

void SFMLInterface::handleMute()
{
    std::cout << "\n"
        << BOLD << BLUE << "┌─ Mute ─────────────────────────────────────┐\n"
        << RESET;
    float start = getFloatInput("Temps de début (secondes)");
    float end = getFloatInput("Temps de fin (secondes)");

    mEditor->mute(start, end);
    mEditor->GenerateWave(mEditor->GetWave());

    std::ostringstream params;
    params << std::fixed << std::setprecision(2) << "début: " << start << "s, fin: " << end << "s";
    operations.push_back({ "Mute", params.str() });

    std::cout << BLUE << "  ✓ Mute: " << params.str() << "\n"
        << RESET;
    std::cout << BOLD << BLUE << "└────────────────────────────────────────────┘\n"
        << RESET;
}

void SFMLInterface::handleAmplify()
{
    std::cout << "\n"
        << BOLD << BLUE << "┌─ Amplify ─────────────────────────────────────┐\n"
        << RESET;
    float start = getFloatInput("Temps de début (secondes)");
    float end = getFloatInput("Temps de fin (secondes)");
    float ampl = getFloatInput("Valeur d'amplifications");

    mEditor->Amplify(start, end, ampl);
    mEditor->GenerateWave(mEditor->GetWave());

    std::ostringstream params;
    params << std::fixed << std::setprecision(2) << "début: " << start << "s, fin: " << end << "s, amplifié de: " << ampl;
    operations.push_back({ "Amplify", params.str() });

    std::cout << BLUE << "  ✓ Amplify: " << params.str() << "\n"
        << RESET;
    std::cout << BOLD << BLUE << "└────────────────────────────────────────────┘\n"
        << RESET;
}

void SFMLInterface::handleFadeIn()
{
    std::cout << "\n"
              << BOLD << BLUE << "┌─ FADE IN ─────────────────────────────────────┐\n"
              << RESET;
    float start = getFloatInput("Temps de début (secondes)");
    float duration = getFloatInput("Durée du fondu (secondes)");

    mEditor->FadeIn(start,duration);
    mEditor->GenerateWave(mEditor->GetWave());

    std::ostringstream params;
    params << std::fixed << std::setprecision(2) << "début: " << start << "s, durée: " << duration << "s";
    operations.push_back({"Fade In", params.str()});

    std::cout << BLUE << "  ✓ Fondu d'entrée: " << params.str() << "\n"
              << RESET;
    std::cout << BOLD << BLUE << "└───────────────────────────────────────────────┘\n"
              << RESET;
}

void SFMLInterface::handleFadeOut()
{
    std::cout << "\n"
              << BOLD << BLUE << "┌─ FADE OUT ────────────────────────────────────┐\n"
              << RESET;
    float start = getFloatInput("Temps de début (secondes)");
    float duration = getFloatInput("Durée du fondu (secondes)");

    mEditor->FadeOut(start, duration);
    mEditor->GenerateWave(mEditor->GetWave());

    std::ostringstream params;
    params << std::fixed << std::setprecision(2) << "début: " << start << "s, durée: " << duration << "s";
    operations.push_back({"Fade Out", params.str()});

    std::cout << BLUE << "  ✓ Fondu de sortie: " << params.str() << "\n"
              << RESET;
    std::cout << BOLD << BLUE << "└───────────────────────────────────────────────┘\n"
              << RESET;
}

void SFMLInterface::handleNormalize()
{
    std::cout << "\n"
              << BOLD << MAGENTA << "┌─ NORMALIZE ───────────────────────────────────┐\n"
              << RESET;
    float targetDB = getFloatInput("Niveau cible (dB, ex: -3.0)");

    mEditor->Normalize(targetDB);
    mEditor->GenerateWave(mEditor->GetWave());

    std::ostringstream params;
    params << std::fixed << std::setprecision(1) << targetDB << " dB";
    operations.push_back({"Normalize", params.str()});

    std::cout << MAGENTA << "  ✓ Normalisation: " << params.str() << "\n"
              << RESET;
    std::cout << BOLD << MAGENTA << "└───────────────────────────────────────────────┘\n"
              << RESET;
}

void SFMLInterface::handleReverse()
{
    std::cout << "\n"
              << BOLD << CYAN << "┌─ REVERSE ─────────────────────────────────────┐\n"
              << RESET;
    float start = getFloatInput("Temps de début (secondes)");
    float end = getFloatInput("Temps de fin (secondes)");

    mEditor->revert(start, end);
    mEditor->GenerateWave(mEditor->GetWave());

    std::ostringstream params;
    params << std::fixed << std::setprecision(2) << start << "s → " << end << "s";
    operations.push_back({"Reverse", params.str()});

    std::cout << CYAN << "  ✓ Section inversée: " << params.str() << "\n"
              << RESET;
    std::cout << BOLD << CYAN << "└───────────────────────────────────────────────┘\n"
              << RESET;
}

void SFMLInterface::handleSpeed()
{
    std::cout << "\n"
              << BOLD << YELLOW << "┌─ SPEED ───────────────────────────────────────┐\n"
              << RESET;
    float factor = getFloatInput("Facteur de vitesse (0.5 = lent, 2.0 = rapide)");

    mEditor->Speed(factor);
    mEditor->GenerateWave(mEditor->GetWave());

    std::ostringstream params;
    params << std::fixed << std::setprecision(2) << factor << "x";
    operations.push_back({"Speed", params.str()});

    std::cout << YELLOW << "  ✓ Vitesse modifiée: " << params.str() << "\n"
              << RESET;
    std::cout << BOLD << YELLOW << "└───────────────────────────────────────────────┘\n"
              << RESET;
}

void SFMLInterface::handleEcho()
{
    std::cout << "\n"
              << BOLD << GREEN << "┌─ ECHO ────────────────────────────────────────┐\n"
              << RESET;
    float delay = getFloatInput("Délai (secondes)");
    float decay = getFloatInput("Atténuation (0.0 - 1.0)");
    int repeats = getIntInput("Nombre de répétitions");

    mEditor->Echo(delay, decay, repeats);
    
    std::ostringstream params;
    params << std::fixed << std::setprecision(2)
           << "délai: " << delay << "s, decay: " << decay << ", rép: " << repeats;
    operations.push_back({"Echo", params.str()});

    std::cout << GREEN << "  ✓ Écho ajouté: " << params.str() << "\n"
              << RESET;
    std::cout << BOLD << GREEN << "└───────────────────────────────────────────────┘\n"
              << RESET;
}

void SFMLInterface::handleSave()
{

    std::cout << "\n"
              << BOLD << CYAN << "┌─ SAVE ──────────────────────────────────────┐\n"
              << RESET;
    std::cout << YELLOW << "  ➤ Nom du fichier : " << RESET;
    std::string filename;
    std::getline(std::cin, filename);

    if (filename.size() < 4 || filename.substr(filename.size() - 4) != ".wav")
    {
        filename += ".wav";
    }

    mEditor->save(filename);

    std::ostringstream params;
    params << std::fixed << std::setprecision(2)
        << "Save File: " << filename;
    operations.push_back({ "Save", params.str() });

    std::cout << GREEN << "  ✓ Fichier sauvegardé : " << filename << "\n"
              << RESET;
    std::cout << BOLD << CYAN << "└───────────────────────────────────────────────┘\n"
              << RESET;
}

void SFMLInterface::showHistory()
{
    std::cout << "\n"
              << BOLD << BLUE << "┌─── Historique des Opérations ────────────────────────────┐\n"
              << RESET;

    if (operations.empty())
    {
        std::cout << "│ " << DIM << "Aucune opération effectuée" << RESET << "\n";
    }
    else
    {
        for (size_t i = 0; i < operations.size(); i++)
        {
            std::cout << "│ " << YELLOW << std::setw(2) << (i + 1) << ". " << RESET
                      << std::setw(12) << std::left << operations[i].name << RESET
                      << DIM << "│ " << RESET << operations[i].params << "\n";
        }
    }

    std::cout << BOLD << BLUE << "└──────────────────────────────────────────────────────────┘\n"
              << RESET;
}

void SFMLInterface::handleMix()
{
    std::cout << "\n" << BOLD << MAGENTA << "┌─ MIX ────────────────────────────────────────────┐\n" << RESET;
    std::cout << YELLOW << "  ➤ Nom du fichier WAV à mixer : " << RESET;
    std::string name;
    std::getline(std::cin, name);
    if (name.empty()) {
        std::cout << RED << "  ✗ Nom de fichier vide\n" << RESET;
        return;
    }

    std::filesystem::path foundPath;
    bool fileFound = false;
    std::filesystem::path p(name);
    if (std::filesystem::exists(p)) {
        foundPath = p; fileFound = true;
    } 
    else {
        std::filesystem::path pWithExt = p;
        if (pWithExt.extension().empty()) 
            pWithExt += ".wav";
        if (std::filesystem::exists(pWithExt)) { 
            foundPath = pWithExt; fileFound = true; 
        }
        else {
            auto maybe = std::filesystem::current_path() / p.filename();
            if (std::filesystem::exists(maybe)) { 
                foundPath = maybe; fileFound = true; 
            }
            else {
                auto maybeExt = std::filesystem::current_path() / pWithExt.filename();
                if (std::filesystem::exists(maybeExt)) { 
                    foundPath = maybeExt; fileFound = true; 
                }
            }
        }
    }
    if (!fileFound) {
        std::cout << RED << "  ✗ Fichier introuvable dans le répertoire courant: " << name << "\n" << RESET;
        return;
    }

    float wA = 0.5f, wB = 0.5f;
    std::cout << YELLOW << "  ➤ Poids piste courante (0.0 - 1.0) [default 0.5]: " << RESET;
    std::string line;
    std::getline(std::cin, line);
    if (!line.empty()) {
        try { 
            wA = std::stof(line); 
        }
        catch(...) { 
            wA = 0.5f;
        }
    }
    std::cout << YELLOW << "  ➤ Poids fichier '" << name << "' (0.0 - 1.0) [default 0.5]: " << RESET;
    std::getline(std::cin, line);
    if (!line.empty()) {
        try { 
            wB = std::stof(line); 
        } 
        catch(...) { 
            wB = 0.5f; 
        }
    }
    bool ok = mEditor->MixWithFile(foundPath, wA, wB);
    if (ok) {
        std::ostringstream params;
        params << "with:" << foundPath.filename().string() << ", wA=" << wA << ", wB=" << wB;
        operations.push_back({"Mix", params.str()});
        std::cout << GREEN << "  ✓ Mix réalisé: " << foundPath.filename().string() << "\n" << RESET;
    } 
    else {
        std::cout << RED << "  ✗ Échec du mix\n" << RESET;
    }

    std::cout << BOLD << MAGENTA << "└──────────────────────────────────────────────────┘\n" << RESET;
}
