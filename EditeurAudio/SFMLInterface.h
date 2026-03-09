#pragma once
#define NOMINMAX
#include <windows.h>
#include <SFML/Graphics.hpp>
#include <iostream>
#include <filesystem>
#include <vector>
#include "XAudio2Player.h"
#include "FileSelect.h"
#include "WAVEditor.h"
#include <chrono>

#define RESET "\033[0m"
#define RED "\033[31m"
#define GREEN "\033[32m"
#define YELLOW "\033[33m"
#define BLUE "\033[34m"
#define MAGENTA "\033[35m"
#define CYAN "\033[36m"
#define BOLD "\033[1m"
#define DIM "\033[2m"

struct Operation
{
	std::string name;
	std::string params;
};

class SFMLInterface
{

public:
	SFMLInterface();
	~SFMLInterface();

	void StartDisplay();
	void Update();
	void Draw();

private:
	int mWindowWidth = 1280;
	int mWindowHeight = 720;

	int mElapsedTime;
	int mTotalLenght;

	std::vector<sf::Drawable *> mDrawables;

	sf::RenderWindow mWindow;
	sf::Font *mFont = nullptr;
	FileSelect *mFileSelect = nullptr;

	WAVEditor *mEditor = nullptr;

	sf::Text TimeInfo;
	sf::Text TrackInfo;

	// Editor design
	sf::RectangleShape mSelectorInterface;
	sf::RectangleShape mButtonInterface;
	sf::RectangleShape mVuMetreInterface;

	// play/stop circular button
	sf::CircleShape mPlayButton;
	sf::CircleShape mStopButton;
	sf::CircleShape mRestartButton;
	bool mPlayHovered = false;
	bool mStopHovered = false;

	std::chrono::steady_clock::time_point mStart;
	std::chrono::steady_clock::time_point mEnd;

	bool mIsPlaying = false;
	int mDisplayElapsedSeconds = 0;

	// Thread Editor
	HANDLE mEditorThread = nullptr;
	DWORD mEditorThreadId = 0;
	DWORD mEditorThreadId2 = 0;

	std::vector<Operation> operations;

	static DWORD WINAPI EditorThreadProc(LPVOID lpParam);

	void clearScreen();
	void printHeader();
	void printMenu();

	float getFloatInput(const std::string &prompt);
	int getIntInput(const std::string &prompt);

	void handleCut();
	void handleCopy();
	void handlePaste();

	void handleMute();
	void handleAmplify();
	void handleFadeIn();
	void handleFadeOut();

	void handleNormalize();
	void handleReverse();
	void handleSpeed();

	void handleEcho();

	void handleSave();

	void showHistory();

	void handleMix();

	sf::CircleShape mPanLeftButton;
	sf::CircleShape mPanRightButton;
	float mPan = 0.0f;  // range de [-1.0, 1.0]
	float mPanStep = 0.1f; // pas

	// pan UI text/icons
	sf::Text mPanLeftIcon;
	sf::Text mPanRightIcon;
	sf::Text mPanValueText;
};
