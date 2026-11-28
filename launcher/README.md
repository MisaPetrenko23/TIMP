# Программная оболочка TIMP

`RUN_TIMP.bat` в корне репозитория — точка входа. Она запускает `launcher/Run-TIMP.ps1`, которая:

1. снимает метку «скачано из интернета» со всех файлов в `bin\`;
2. проверяет наличие `MFCApplication1.exe`, `CAESARCIPHERDB.FDB`, `fbclient.dll` и `firebird\plugins\engine12.dll`;
3. устанавливает переменную `FIREBIRD = <repo>\bin\firebird`, чтобы не требовалась установка RedDatabase;
4. запускает программу и дожидается её закрытия;
5. пишет журнал в `logs\launcher.log` (папка исключена из Git).

## Запуск

Двойной щелчок по `RUN_TIMP.bat` откроет меню:

```text
  1  Run program
  2  Unblock downloaded files
  3  Check bundle
  4  Check database counts
  0  Exit
```

Без меню (сразу запуск программы):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\launcher\Run-TIMP.ps1 -NoMenu
```

Пропустить разблокировку:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\launcher\Run-TIMP.ps1 -NoMenu -SkipUnblock
```

## Назначение

Оболочка нужна для надёжного запуска готовой сборки из `bin\`, когда RedDatabase не установлена на машине, а файл `exe` скачан из GitHub и заблокирован SmartScreen/Windows.
