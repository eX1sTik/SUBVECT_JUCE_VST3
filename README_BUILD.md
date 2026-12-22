# SUBVECT — Автоматическая сборка VST3 на GitHub (без установки компилятора)

Этот архив уже содержит готовый workflow **GitHub Actions** (`.github/workflows/build-vst3.yml`).
Компилировать C++ локально **не нужно** — GitHub сам соберёт готовые плагины **SUBVECT.vst3** (Windows и macOS) и **SUBVECT.component** (AU для macOS).

## Как получить готовый VST3 за 5 минут
1. Распакуйте архив `SUBVECT_VST3_JUCE.zip`.
2. Создайте новый пустой репозиторий на [github.com/new](https://github.com/new).
3. Загрузите **все файлы и папки** из распакованной папки `SUBVECT_JUCE_VST3` (включая скрытую папку `.github/workflows/build-vst3.yml`).
   - *Совет:* через веб-интерфейс GitHub (Upload files) убедитесь, что файл `.github/workflows/build-vst3.yml` попал в репозиторий. Либо выполните в терминале:
     ```bash
     git init && git add . && git commit -m "Initial SUBVECT VST3"
     git branch -M main
     git remote add origin https://github.com/ВАШ_НИК/SUBVECT.git
     git push -u origin main
     ```
4. Откройте вкладку **Actions** в репозитории → дождитесь завершения сборки (~4–7 минут).
5. Скачайте готовые архивы из раздела **Artifacts**:
   - `SUBVECT-Windows` → внутри `SUBVECT.vst3`
   - `SUBVECT-macOS` → внутри `SUBVECT.vst3` и `SUBVECT.component` (AU)

## Установка в Ableton Live
- **Windows:** скопируйте `SUBVECT.vst3` в `C:\Program Files\Common Files\VST3\`
- **macOS:** скопируйте `SUBVECT.vst3` в `~/Library/Audio/Plug-Ins/VST3/` (и при необходимости `SUBVECT.component` в `~/Library/Audio/Plug-Ins/Components/`)
- В Ableton откройте **Preferences → Plug-Ins → Rescan**.
- Найдите **SUBVECT Audio → SUBVECT** и добавьте на дорожку с бас-гитарой.
- Для минимальной задержки в режиме Synth используйте **Buffer Size: 128** или **256 samples**.

## Архитектура DSP (текущий пресет уже зашит по умолчанию)
- **Synth (Boss SYB-3 / SYB-5):** `YinPitchTracker.h`, `PolyBlepOscillator.h`, `MoogLadderFilter.h`
- **Modern (Fusion / Neo-Soul / R&B):** `ModernBassChain.h` (кроссовер Линквица-Райли, моно-суб компрессия, `tanh` преамп, компрессор 6:1–8:1, стерео-хорус >200 Гц)
