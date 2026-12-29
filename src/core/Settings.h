#ifndef OGNENNYOSTROV_SETTINGS_H
#define OGNENNYOSTROV_SETTINGS_H

/** Choices of the user in the options menu */

class Settings {
public:
    static constexpr int CHARACTER_COUNT = 4;

    Settings();

    void changeBrightness(int delta);
    void changeVolume(int delta);
    void changeCharacter(int step);

    [[nodiscard]] int getBrightness() const { return m_brightness; }
    [[nodiscard]] int getVolume() const { return m_volume; }
    [[nodiscard]] int getCharacter() const { return m_character; }

private:
    int m_brightness;   // percent, from 20 to 100
    int m_volume;       // percent, from 0 to 100
    int m_character;
};

#endif // OGNENNYOSTROV_SETTINGS_H
