#pragma once

#include <SFML/Graphics.hpp>
#include <filesystem>
#include <vector>
#include <string>
#include "Button.h"
#include <mutex>

class FileSelect : public sf::Drawable
{
public:
    FileSelect() = default;
    FileSelect(const sf::Font& font, const std::filesystem::path& directory);

    void setDirectory(const std::filesystem::path& directory);
    void handleEvent(const sf::Event& event, const sf::RenderWindow& window);
    void updateLayout(const sf::RenderWindow& window);

    std::filesystem::path getSelected() const;
    bool hasSelection() const;
    void clearSelection();


private:
    virtual void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

    const sf::Font* mFont = nullptr;
    std::vector<std::filesystem::path> mFiles;
    std::vector<Button> mButtons;

    std::filesystem::path mSelected;
    std::filesystem::path mDirectory;

    std::filesystem::path mPreviousSelection;


    float mSpacing = 4.f;
    sf::Vector2f mButtonSize = {200.f, 28.f};
    sf::Vector2f mOrigin = {10.f, 10.f};

    mutable std::mutex mMutex; 
};
