# Development workflow

1. Fork, and branch from `main`: `feat/…`, `fix/…`, `docs/…` or `test/…`. `main` always works.
2. Keep a pull request to one thing.
3. Before you send it:

   ```sh
   ./bin/clang-format-fix      # needs clang-format 21
   python test/run.py
   pio run
   ```

4. Write the title like a commit: `feat: show sprint results`, `fix: wrong gap after a red flag`. The first word is
   `feat`, `fix`, `docs`, `test`, `refactor`, `perf`, `build`, `ci` or `chore`.
5. Fill in the template. If a screen changed, the new picture in `test/images` shows it.

GitHub runs the same checks. A pull request is merged when they pass.

What you contribute comes under the project's [MIT licence](../../LICENSE), so it must be your own work, or have a
licence that allows it and is named in `licenses/README.md`. No logos, photos or recordings of Formula 1 or the teams.

Code style: C++20, no exceptions, small functions, plain words. Comments say why, or what isn't obvious. The texts on
the screen are short, friendly English without jargon.

## Releases

1. Set `version` in `platformio.ini`, and merge that.
2. Test on a device: every screen, one race from before 2011, one from 2011 to 2022, one from 2023 on, sleep and wake.
3. Publish a release on GitHub with the tag `v<version>`. The workflow builds the firmware and attaches it with
   `install.py` and the licences.
