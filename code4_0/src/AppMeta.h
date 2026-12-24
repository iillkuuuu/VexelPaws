#pragma once
#define APP_NAME_LIT "VexelPaws"
#define APP_VERSION_LIT "4.0"
#define APP_CONFIG_FILE_LIT "config.txt"
namespace AppMeta {
inline constexpr const char *Name = APP_NAME_LIT;
inline constexpr const char *Version = APP_VERSION_LIT;
inline constexpr const char *FullTitle = APP_NAME_LIT " v" APP_VERSION_LIT;
inline constexpr const char *ConfigFile = APP_CONFIG_FILE_LIT;
inline constexpr const char *SingleInstanceMutex = APP_NAME_LIT "SingleInstanceMutex";
inline constexpr const char *TrayClass = APP_NAME_LIT "TrayClass";
inline constexpr const char *TrayWindowTitle = APP_NAME_LIT "Tray";
inline constexpr const char *FirstRunClass = APP_NAME_LIT "FirstRunClass";
inline constexpr const char *SettingsClass = APP_NAME_LIT "SettingsClass";
inline constexpr const char *WelcomeTitle = APP_NAME_LIT " v" APP_VERSION_LIT " - Добро пожаловать!";
inline constexpr const char *FirstRunTitle = APP_NAME_LIT " v" APP_VERSION_LIT " - Первый запуск";
inline constexpr const char *ExeFile = APP_NAME_LIT ".exe";
inline constexpr const char *UpdaterUserAgent = APP_NAME_LIT "Updater/" APP_VERSION_LIT;
inline constexpr const char *GithubRawBase = "https://raw.githubusercontent.com/iillkuuuu/" APP_NAME_LIT "/main/app/";
inline constexpr const char *UpdateTitle = "Обновление " APP_NAME_LIT;
inline constexpr const char *SettingsTitle = APP_NAME_LIT " v" APP_VERSION_LIT " - Настройки";
}
