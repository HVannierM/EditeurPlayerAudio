#pragma once

#include <SFML/Graphics.hpp>
#include <functional>
#include <string>

class Button : public sf::Drawable
{
public:
    Button() = default;
    Button(const sf::Font* font, const std::string& text, const sf::Vector2f& position, const sf::Vector2f& size);

    void setPosition(const sf::Vector2f& pos);
    void setSize(const sf::Vector2f& size);
    void setText(const std::string& text);

    void setCallback(std::function<void()> cb);

    void handleEvent(const sf::Event& event, const sf::RenderWindow& window);
    bool isHovered() const { return mHovered; }
    bool wasClicked();

private:
    virtual void draw(sf::RenderTarget& target, sf::RenderStates states) const override;

    sf::RectangleShape mBackground;
    const sf::Font* mFont = nullptr;
    std::string mLabel;
    unsigned mCharacterSize = 18;

    bool mHovered = false;
    bool mClicked = false;
    std::function<void()> mCallback;
};
