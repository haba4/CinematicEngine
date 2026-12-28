# Cinematic Engine · CE_002 candidate

Из корня распакованного архива в PowerShell:

```powershell
python render.py coast
```

Результат: `renders/coast.mp4`, 6 секунд без звука, 1920×1080, 24 кадра/с, 24 сэмпла, H.264 BT.709. Программа сама собирает C++ в `.build/`, запускает аппаратный D3D11 и проверяет декодирование FFmpeg. Одноимённый результат заменяется после успешной проверки.

Нужны Windows x64, аппаратный D3D11 FL 11.0+, системный D3DCompiler, `clang++` LLVM-MinGW, Python 3 и `ffmpeg` с libx264, `ffprobe` в PATH. Проверено на NVIDIA RTX 5060 Ti. Не нужны pip-пакеты, сервисы, исходники фильмов или платные вызовы.

Для своего проекта начните с `profiles/coast/film/film.cpp` в личной копии. Минимальная сцена и справочник: `ENGINE_CAPABILITIES.md`. Происхождение: `PROVENANCE.md`. Исходные профили доступны по прежним именам. CE_002 не является принятым релизом. MIT: `LICENSE`.
