# Проверки

CTest запускает `NextBaseTests`: валидный YAML, некорректный YAML, проверку имён таблиц, преобразование Integer и uppercase, отклонение некорректного числа, создание временной SQLite-базы и чтение вставленной записи.

Запуск после сборки: `ctest --test-dir build -C Release --output-on-failure`.
