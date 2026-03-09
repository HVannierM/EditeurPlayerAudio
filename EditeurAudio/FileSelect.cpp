#include "FileSelect.h"
#include <filesystem>

FileSelect::FileSelect(const sf::Font& font, const std::filesystem::path& directory)
{
    mFont = &font;
    setDirectory(directory);
}

void FileSelect::setDirectory(const std::filesystem::path& directory)
{
    mDirectory = directory;
    mFiles.clear();
    mButtons.clear();

    if (!std::filesystem::exists(directory)) return;

    for (auto& entry : std::filesystem::directory_iterator(directory)) {
        if (!entry.is_regular_file()) continue;
        if (entry.path().extension() == ".wav") {
            mFiles.push_back(entry.path());
        }
    }

    sf::Vector2f pos = mOrigin;
    for (auto& p : mFiles) {
        std::string name = p.filename().string();
        Button b(mFont, name, pos, mButtonSize);
        std::filesystem::path pcopy = p;
        // setcallback pour set l'action du bouton (quand on clock dessus)
        b.setCallback([this, pcopy]() {
            std::lock_guard<std::mutex> lock(mMutex);
            mSelected = pcopy;
        });
        mButtons.push_back(std::move(b));
        pos.y += mButtonSize.y + mSpacing;
    }
}

void FileSelect::handleEvent(const sf::Event& event, const sf::RenderWindow& window)
{
    for (auto& b : mButtons) {
        b.handleEvent(event, window);
    }
}

void FileSelect::draw(sf::RenderTarget& target, sf::RenderStates states) const
{
    for (const auto& b : mButtons) {
        target.draw(b, states);
    }
}

std::filesystem::path FileSelect::getSelected() const {
    std::lock_guard<std::mutex> lock(mMutex);
    return mSelected;
}

bool FileSelect::hasSelection() const {
    std::lock_guard<std::mutex> lock(mMutex);
    return !mSelected.empty();
}

void FileSelect::clearSelection() {
    std::lock_guard<std::mutex> lock(mMutex);
    mSelected.clear();
}
