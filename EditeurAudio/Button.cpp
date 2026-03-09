#include "Button.h"

Button::Button(const sf::Font* font, const std::string& text, const sf::Vector2f& position, const sf::Vector2f& size)
{
    mFont = font;
    mLabel = text;

    mBackground.setPosition(position);
    mBackground.setSize(size);
    mBackground.setFillColor(sf::Color(200, 200, 200));
}

void Button::setPosition(const sf::Vector2f& pos)
{
    mBackground.setPosition(pos);
}

void Button::setSize(const sf::Vector2f& size)
{
    mBackground.setSize(size);
}

void Button::setText(const std::string& text)
{
    mLabel = text;
}

void Button::setCallback(std::function<void()> cb)
{
    mCallback = std::move(cb);
}

void Button::handleEvent(const sf::Event& event, const sf::RenderWindow& window)
{
    sf::Vector2f mousePos = window.mapPixelToCoords(sf::Mouse::getPosition(window));
    if (mBackground.getGlobalBounds().contains(mousePos)) {
        mHovered = true;
        mBackground.setFillColor(sf::Color(180, 180, 180));

        if (event.is<sf::Event::MouseButtonPressed>()) {
            if (const auto* mb = event.getIf<sf::Event::MouseButtonPressed>()) {
                if (mb->button == sf::Mouse::Button::Left) {
                    mClicked = true;
                }
            }
        }
        else if (event.is<sf::Event::MouseButtonReleased>()) {
            if (const auto* mb = event.getIf<sf::Event::MouseButtonReleased>()) {
                if (mb->button == sf::Mouse::Button::Left) {
                    if (mClicked) {
                        if (mCallback) mCallback();
                        mClicked = false;
                    }
                }
            }
        }
    }
    else {
        mHovered = false;
        mBackground.setFillColor(sf::Color(200, 200, 200));
    }
}

bool Button::wasClicked()
{
    if (mClicked) {
        mClicked = false;
        return true;
    }
    return false;
}

void Button::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
    target.draw(mBackground, states);
    if (mFont && !mLabel.empty()) {
        sf::Text t(*mFont, mLabel, mCharacterSize);
        t.setFillColor(sf::Color::Black);
        const auto tb = t.getLocalBounds();
        t.setOrigin({tb.position.x + tb.size.x / 2.f, tb.position.y + tb.size.y / 2.f});
        t.setPosition(mBackground.getPosition() + mBackground.getSize() / 2.f);
        target.draw(t, states);
    }
}
