MUSIC VOCAL FORGE v0.2 — VST3-плагин для FL Studio (Windows)

ОБНОВЛЕНИЕ УЖЕ СОЗДАННОГО РЕПОЗИТОРИЯ НА GITHUB
1. Распакуйте архив. Откройте свой репозиторий на github.com → Add file → Upload files.
2. Перетащите ТО, ЧТО ЛЕЖИТ ВНУТРИ распакованной папки (CMakeLists.txt, Source, Test, .github, installer.iss, README_RU.txt), а не саму папку.
   Файлы с теми же именами заменятся новыми. Нажмите Commit changes.
3. Вкладка Actions: сборка стартует сама (10-15 минут). Дождитесь зелёной галочки.
4. Откройте сборку → внизу Artifacts → MUSIC-Vocal-Forge-Installer → внутри MUSIC-Vocal-Forge-Setup.exe. Запустите (установщик ставит плагин в C:\Program Files\Common Files\VST3).
   Запасной вариант: артефакт MUSIC-Vocal-Forge-VST3-folder → папку «MUSIC Vocal Forge.vst3» скопировать в C:\Program Files\Common Files\VST3
5. Закройте FL Studio, затем: Options → Manage plugins → Find installed plugins (старую версию плагина установщик заменит).

ТРЕБОВАНИЯ: FL Studio с поддержкой VST3 (рекомендуется 20.8 и новее), Windows 10/11 64-bit, ~100 МБ свободного места на диске C:.

ЧТО НОВОГО В 0.2
Исправлены пресеты и ручки; список пресетов в шапке; дисторшн; авто-сведение; вкладка «Голос» (новый анализ пола и регистра);
вырез бита под вокал (режим «БИТ»); выравнивание дубля по лиду; новый калькулятор (Valhalla Delay / VintageVerb);
плавные анимации и переливающийся зелёный фон; значения ручек с точностью до сотых.
