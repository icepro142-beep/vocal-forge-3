MUSIC VOCAL FORGE v0.3 — VST3-плагин для FL Studio (Windows)

ОБНОВЛЕНИЕ РЕПОЗИТОРИЯ НА GITHUB
1. Распакуйте архив. Откройте репозиторий на github.com → Add file → Upload files.
2. Перетащите ТО, ЧТО ЛЕЖИТ ВНУТРИ распакованной папки (CMakeLists.txt, Source, Test, .github, installer.iss, README_RU.txt), а не саму папку.
   Папка Source теперь содержит подпапку third_party (библиотека сдвига высоты, лицензия MIT): загрузите её тоже.
   Файлы с теми же именами заменятся. Нажмите Commit changes.
3. Вкладка Actions: сборка стартует сама (10-15 минут). Дождитесь зелёной галочки.
4. Откройте сборку → внизу Artifacts → MUSIC-Vocal-Forge-Installer → MUSIC-Vocal-Forge-Setup.exe.
   Запасной вариант: артефакт MUSIC-Vocal-Forge-VST3-folder → папку «MUSIC Vocal Forge.vst3» в C:\Program Files\Common Files\VST3
5. Закройте FL Studio. Options → Manage plugins → Find installed plugins.

ТРЕБОВАНИЯ: FL Studio с поддержкой VST3 (рекомендуется 20.8 и новее), Windows 10/11 64-bit, ~100 МБ свободного места на диске C:.

ЧТО НОВОГО В 0.3
Автотюн и питч-коррекция (тональность, лад, ноты, пресеты); дабл выравнивается по лиду без записи; связь каналов (вырез бита без маршрутизации);
мастеринг (LUFS, лимитер); авто-сведение по полному анализу голоса; роли лид / дабл / бэк; реверб нового типа; ещё 6 стилей;
тёмная тема, ввод значений кликом по ручке; вкладка «Калькулятор» перед «Помощью».

ЛИЦЕНЗИИ
Плагин написан на JUCE (AGPLv3 или коммерческая лицензия JUCE). Если вы планируете распространять плагин, учтите условия JUCE.
Сдвиг высоты: Signalsmith Stretch (MIT), файлы лицензий лежат в Source/third_party/signalsmith.
