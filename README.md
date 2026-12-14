# NextBase Manager + YAML Studio

Набор из двух нативных Windows-приложений для импорта данных по YAML-схемам и управления SQLite.

## Приложения
- **NextBase Manager** — импорт TXT/CSV/JSON/XLSX, проверка записей, предпросмотр, SQLite Database Explorer, резервное копирование и экспорт.
- **NextBase YAML Studio** — отдельный редактор и генератор YAML-конфигураций с настройками полей, типов, обязательности, уникальности, значений по умолчанию, преобразований, описаний и предпросмотром YAML.

## Индивидуальная подсказка для каждого YAML
Каждая конфигурация может содержать собственное поле верхнего уровня `hint`. Manager показывает подсказку именно загруженного файла. YAML Studio позволяет редактировать её и сохранять вместе со схемой.

Пример:
```yaml
version: 1
table: inventory
hint: |
  Вводи одну запись на строку.
  Пример: HRN:520 TOVAR:8SHTUK
columns:
  - name: HRN
    source: HRN
    type: Integer
    required: true
    unique: true
  - name: TOVAR
    source: TOVAR
    type: Text
    required: true
```

Полный пример: `examples/basic.yml`.

## Сборка Windows 10/11 x64
Нужны Visual Studio 2022 (Desktop development with C++), Qt 6.8+ MSVC 2022 x64, CMake и vcpkg.

```powershell
vcpkg install yaml-cpp:x64-windows sqlite3:x64-windows
cmake -S . -B build -A x64 -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_INSTALLATION_ROOT/scripts/buildsystems/vcpkg.cmake"
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
windeployqt build\Release\NextBaseManager.exe
windeployqt build\Release\NextBaseYamlStudio.exe
```

Сборка создаёт `NextBaseManager.exe` и `NextBaseYamlStudio.exe`. Оба приложения публикуются в CI artifact и входят в установщик.
