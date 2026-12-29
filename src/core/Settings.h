#ifndef OGNENNYOSTROV_SETTINGS_H
#define OGNENNYOSTROV_SETTINGS_H

/** Choices of the user in the options menu */

struct Settings {
    static constexpr int CHARACTER_COUNT = 4;

    int brightness = 100;   // percent, from 20 to 100
    int volume = 100;       // percent, from 0 to 100
    int character = 0;

    void changeBrightness(int delta);
    void changeVolume(int delta);
    void changeCharacter(int step);
};

#endif // OGNENNYOSTROV_SETTINGS_H
