GH0ST Persistent Mags v1.0 (by SlurpeeKat) - ejected magazines stay on the ground longer, NO UE4SS needed

INSTALL: put GH0ST_PersistentMags.asi + GH0ST_PersistentMags.ini in Stalker2\Binaries\Win64 (needs an ASI loader, e.g. Ultimate ASI Loader as version.dll).
SETTING: Seconds= in the .ini (default 90; the game's own value is 15).

HOW IT WORKS:
- Every reload montage has an AnimNotify_EjectMagazine. Its Notify() spawns an AEjectedMagazine and calls
  AActor::SetLifeSpan(magazine, Notify->LifeSpan). Every base-game montage stores LifeSpan = 15.0.
- The .asi redirects that one call (exe+0x67F060B) through a tiny hook: SetLifeSpan(magazine, max(LifeSpan, Seconds)).
- It checks the exact game bytes first. On any other game build it changes nothing and writes that to GH0ST_PersistentMags.log.
- Log: the first 3 dropped magazines are listed (game lifespan -> new lifespan).

SOURCE: pmags.cpp + build.sh (clang + lld-link, no CRT). Free to use / merge into Persistent Shells.
