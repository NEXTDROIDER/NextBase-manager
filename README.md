# NextBase Manager

Нативное Windows-приложение для преобразования текстовых записей по YAML-схеме и сохранения результата в SQLite.

> Текущий статус: начальная рабочая версия ядра импорта и оболочки интерфейса (0.1.0). Полный Database Explorer, визуальный Schema Designer, расширенные фильтры и экспорт будут добавляться отдельными этапами.

## Возможности текущей версии
- Qt 6 Widgets, C++20, CMake.
- Загрузка YAML через yaml-cpp и проверка схемы.
- Типизация Text, Integer, Real, Boolean, Date, DateTime.
- Встроенные трансформации uppercase/lowercase.
- Значения по умолчанию, required и предупреждения о неизвестных полях.
- Ручной ввод и импорт TXT в предпросмотр.
- Создание таблицы SQLite и параметризованная вставка записей.
- Тёмная графитовая тема с бирюзовыми акцентами.

## Пример
Конфигурация: [examples/basic.yml](examples/basic.yml)

Вход:
```text
HRN:520 TOVAR:8SHTUK
```
Результат: HRN = 520, TOVAR = 8SHTUK.

## Сборка Windows 10/11 x64
Требуется Visual Studio 2022 (Desktop development with C++), Qt 6.8+ MSVC 2022 x64, CMake, Ninja или генератор Visual Studio, vcpkg.

```powershell
vcpkg install yaml-cpp:x64-windows
cmake -S . -B build -A x64 -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_INSTALLATION_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
windeployqt build\Release\NextBaseManager.exe
```

## Запуск
1. Откройте YAML-файл.
2. Выберите SQLite-файл (можно создать новый).
3. Вставьте текст или загрузите TXT.
4. Обработайте и проверьте предпросмотр.
5. Добавьте корректные строки в базу.

## Безопасность
YAML задаёт только декларативные поля и разрешённые трансформации. Произвольный код или команды из конфигурации не выполняются.

## CI
Workflow Windows CI собирает Release x64 и публикует EXE с runtime-файлами как artifact. Сборка установщика публикуется при создании тега `v*`.
