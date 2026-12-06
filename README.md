# user-update-block

PlayStation 4 homebrew payloads that lock and unlock title patch install and 
subsequently, can be used to block other folders in `/user/` from writing. 
Doesn't disable app update package automatic download from unblocked PSN.

Tested to work with GoldHEN BinLoader.

## What it does

- Walks each target, sets `chflags` on every file and folder, and on
  the target folder itself last. Symlinks are skipped
- A refused path is counted and written to klog, but the walk continues.

To undo, run the unblock payload. It clears the flags with on the same targets.

## Warnings

- While the flags are on, the application cannot be updated, reinstalled or
  uninstalled, the console cannot remove or replace the patch data. Clear the
  flags first with unblocker.
- BGFT still downloads the update into `/user/bgft/task/<id>/`; the install
  fails at the end and the console retries on its next check. The download is
  not prevented.
- `--path /user/appmeta` freezes the metadata the home screen draws (icon,
  name, version). `--path /user/app` blocks base-game installs. Do not lock
  `/user` itself or `/user/home` unless that is exactly what you want.
- If a folder is already locked by something else, setting the flags again
  fails and is reported; clearing with `0` also clears flags this payload did
  not set.

## Build
```sh
./build.sh                                  # all titles: /user/patch
./build.sh --title CUSA00960                # only that application
./build.sh --path /user/appmeta             # also that folder, recursively
./build.sh --path /user/appmeta;/user/patch/CUSA00960
```

Both payloads are built:

- `build/user-update-block.bin`
- `build/user-update-unblock.bin`

`--title` replaces the default target with `/user/patch/<TITLE_ID>`, so the
root `/user/patch` is left alone and other applications are not touched.

`--path` adds folders to the target list: without `--title` the default
`/user/patch` stays in it, with `--title` the title's folder is the base and the
extra paths are added to it. Every path has to be under `/user` and is locked
recursively, including itself. Build the unblock payload with the same options
as the block payload, otherwise it clears a different set of folders.

Without `--title` the target includes `/user/patch` itself, so a title that
never had a patch cannot get its first one either.

## Credits

The freestanding runtime in `src/ps4` comes from the `vaf-install` payload and
is GPL-3; see `LICENSE`.

Special thanks to Salru13 for inspiration.
