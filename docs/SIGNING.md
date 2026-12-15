# Signing OBS Phone releases — a simple guide for the owner

> Status: **no release signing is wired up yet** (checked at time of writing).
> The `release` build type in
> `platform/android/app/build.gradle.kts` has no `signingConfig`, and CI only
> builds `assembleDebug`. This guide shows how to fix that when you are ready.
> **No real keystore or password was created while writing this guide** — the
> commands below are for you to run yourself, later, on your own machine.

## 1. Why the current APKs are unsafe to share

Every Android app file (APK) must be "signed" — think of it as a wax seal
that says *who made this file*. Android only lets the seal be checked like
this: **an update is accepted only if it carries the exact same seal as the
version already installed.**

The problem: so far we ship **debug-signed** APKs. The debug seal is not
secret. The same debug key (password: `android`) ships inside every Android
SDK install on Earth. It is like a house key that is photocopied and handed
to everyone.

That means anyone can:

1. Take our app code (it is public, GPL),
2. Add whatever they like to it (for example: secretly record with the
   camera/microphone, or steal the stream key the user types),
3. Sign it with the public debug key,
4. Send it to a user as "OBS Phone update v0.5".

Android will happily install it **as an update**, because the seal matches —
and it keeps the permissions the user already granted (camera, microphone).
The user sees the same app name and icon. There is no warning.

A debug-signed APK also has `debuggable="true"`, which lets someone with USB
debugging access look inside the app's private storage.

**The fix is simple:** make your own private seal *once*, keep it secret
forever, and sign every release with it. Then nobody else can fake an update,
because they do not have your seal.

What signing does **not** do: it does not prove the code is safe — it only
proves "this came from the same person as the last version." That is exactly
the protection sideload users need.

## 2. Before you start — three rules

1. **Losing the key file or its password is permanent.** You could never
   publish an update again; every existing user would have to uninstall your
   app and install a fresh one. Backing up (step 4) is not optional.
2. **Never commit the key file or passwords to git/Web/email/chat.** Once
   they are public, the seal is worthless forever — you cannot "unshare" them.
3. **Type the passwords yourself** when prompted. Do not paste real passwords
   into any document, ticket, or chat — including this file.

## 3. Step 1 — create your personal release keystore

This creates one small file that *is* your seal. Run it yourself, once.

On this machine, the JDK 21 `keytool` lives at
`~/.local/opt/jdk-21/bin/keytool` (verified present). Open a terminal and run:

```sh
mkdir -p ~/.obs-phone-signing && chmod 700 ~/.obs-phone-signing

~/.local/opt/jdk-21/bin/keytool -genkeypair -v \
  -keystore ~/.obs-phone-signing/obs-phone-release.jks \
  -storetype PKCS12 \
  -alias obsphone \
  -keyalg RSA -keysize 2048 \
  -validity 10000
```

In plain words:

- `-keystore …/obs-phone-release.jks` — the file to create, **outside the repo**
  (in your home folder, never inside the project folder).
- `-alias obsphone` — the name of your seal inside that file.
- `-keysize 2048` / `-validity 10000` — a strong key, valid ~27 years so you
  never have to redo this.

You will be asked a few questions (your name/organisation — any honest answers
are fine, this is self-signing, not a public certificate) and for two
passwords. You may reuse one password for both to keep it simple, but store it
in a password manager.

> ⚠️ This guide deliberately did **not** run that command. Creating the file
> is your step, because the passwords must only ever exist in your head and
> your password manager.

## 4. Step 2 — keep it safe, and out of git

- Back up `~/.obs-phone-signing/obs-phone-release.jks` **and its password**
  in two places (e.g. password manager + an encrypted USB stick kept at home).
  A plain second copy on the same laptop disk is not a backup if the disk dies.
- Make sure the file can never be committed by accident. Current state of
  `.gitignore` (checked 2026-12-15 — all three patterns already added by
  the Coordinator):

  | Pattern | Already ignored? |
  |---|---|
  | `*.keystore` | ✅ yes (`.gitignore:30`) |
  | `*.jks` | ✅ yes (`.gitignore:61`) |
  | `keystore.properties` | ✅ yes (`.gitignore:62`) |

  These are the lines now in `.gitignore` (lines 30 and 61-62; line 31 is
  the one exception, `!debug.keystore`, so the shared Android debug key
  can still be committed):

  ```gitignore
  *.keystore
  *.jks
  keystore.properties
  ```

- Before every commit, run `git status` and confirm no `.jks`, `.keystore`,
  or `keystore.properties` file is listed. If one ever appears: stop, remove
  it from the commit, and treat the key as leaked (make a new one in step 3).

## 5. Step 3 — tell Gradle where your seal is (no secrets in code)

Create a small file `platform/android/keystore.properties` — **on your
machine only, never committed** (hence the `.gitignore` line above):

```properties
storeFile=/home/YOURNAME/.obs-phone-signing/obs-phone-release.jks
storePassword=THE_PASSWORD_YOU_TYPED_IN_STEP_1
keyAlias=obsphone
keyPassword=THE_PASSWORD_YOU_TYPED_IN_STEP_1
```

Then add this wiring to `platform/android/app/build.gradle.kts`. It reads the
file above if present, and builds unsigned (as today) if it is absent — so
other contributors and CI keep working:

```kotlin
import java.util.Properties

val keystorePropsFile = rootProject.file("keystore.properties")
val keystoreProps = Properties().also { props ->
    if (keystorePropsFile.exists()) {
        keystorePropsFile.inputStream().use { props.load(it) }
    }
}

// inside android { ... }, before buildTypes { ... }:
signingConfigs {
    create("release") {
        if (keystorePropsFile.exists()) {
            storeFile = file(keystoreProps.getProperty("storeFile"))
            storePassword = keystoreProps.getProperty("storePassword")
            keyAlias = keystoreProps.getProperty("keyAlias")
            keyPassword = keystoreProps.getProperty("keyPassword")
        }
    }
}

// inside buildTypes.getByName("release") { ... } (or release { ... }):
signingConfig = signingConfigs.getByName("release")
```

No real password appears in code — only in your private `keystore.properties`.
(For CI later: the same four values can come from CI secrets/environment
instead of the file; the snippet stays the same.) Turning on minification
(`isMinifyEnabled = true`) is a separate, optional step — test it on a phone
first; signing alone does not require it.

## 6. Step 4 — build a signed release and check it

```sh
cd platform/android
export JAVA_HOME="$HOME/.local/opt/jdk-21"
"$HOME/.local/opt/gradle-8.11.1/bin/gradle" :app:assembleRelease --no-daemon
```

Your signed file appears at:

```text
platform/android/app/build/outputs/apk/release/app-release.apk
```

Verify the seal is really yours (and not the debug key):

```sh
"$HOME/Android/Sdk/build-tools/35.0.0/apksigner" verify --verbose --print-certs \
  app/build/outputs/apk/release/app-release.apk
```

The printed certificate should be the one you just created. Then, on a test
phone: **uninstall the old debug build first** (a different seal cannot
update in place — Android will refuse, which is the protection working),
install the release APK, and confirm the app still works. From now on, every
update must be built with the same keystore or Android will refuse it too.

## 7. Step 5 — checksums, so downloaders can verify their copy

Next to every release APK, publish a checksum file and put its contents in
the release notes:

```sh
cd platform/android/app/build/outputs/apk/release
sha256sum app-release.apk > SHA256SUMS.txt
cat SHA256SUMS.txt   # paste this text into the GitHub release notes
```

A user who downloads the APK can check their copy is the exact file you
published:

```sh
sha256sum -c SHA256SUMS.txt    # must print: app-release.apk: OK
```

In plain words: the checksum proves *the download was not damaged or swapped
in transit*; your signature seal (step 4) proves *who published it*. Users
need both, and both are cheap.

## 8. Round-2 cheapest security wins — checklist

The three cheapest fixes from the round-2 audit, with status at time of
writing (re-checked against the current code):

- [ ] **Password keyboard for the stream key** — *status: not done; UI agent handling.*
  The key field in `MainActivity.kt` only masks the text visually; without a
  real password keyboard type, the phone's keyboard may learn the key as
  ordinary typed text. Fix (one line in the key text field):
  `keyboardOptions = KeyboardOptions(keyboardType = KeyboardType.Password)`.
- [ ] **Remove the default LAN server URL** — *status: not done.*
  The app still defaults to `rtmp://192.168.1.10/live`
  (`MainActivity.kt:84`), so one tap on "Go live" can send a real stream key
  to whoever owns that address on café/hotel Wi-Fi. Fix: default to empty,
  and show the destination before connecting.
- [ ] **Stop the screen-share foreground service when consent fails** —
  *status: not done.* The service still returns `START_STICKY`
  (`ScreenShareService.kt:48`) and `stopService(...)` is only called on the
  success path (`ScreenShareController.kt:160`), so a failed consent can leave
  a permanent "sharing your screen" notice that is not true. Fix: stop the
  service on every failure path; return `START_NOT_STICKY`.

## 9. Release-day checklist (once signing is set up)

1. `git status` — no `.jks`, `.keystore`, or `keystore.properties` anywhere.
2. Build `:app:assembleRelease`; verify with `apksigner` (not the debug cert).
3. Install once on a test phone (uninstall the debug build first).
4. `sha256sum app-release.apk` — paste the checksum into the release notes.
5. Upload **only** `app-release.apk` (never the debug APK) as the release asset.
6. Announce in the notes: "Previous debug builds must be uninstalled first;
   future updates will be signed with the same release key."
