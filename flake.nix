{
  description = "latch: cross-platform KeePass-compatible password manager with native cloud sync (Rust + Qt Quick)";

  # Same nixpkgs revision as grove and canopy, so latch uses the Qt build the
  # desktop's style and platform plugins were made for.
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/ab5c18fdedfc8f9bbc9d773f10a540790e2787a7";

  outputs = { self, nixpkgs }:
    let
      systems = [ "x86_64-linux" "aarch64-linux" ];
      forAll = f: nixpkgs.lib.genAttrs systems (system: f nixpkgs.legacyPackages.${system});
      qtFor = pkgs: with pkgs.qt6; [ qtbase qtdeclarative qtsvg qtwayland qtimageformats ];
      qtEnvFor = pkgs: pkgs.qt6.env "qt-latch-${pkgs.qt6.qtbase.version}" ((builtins.tail (qtFor pkgs)) ++ [ pkgs.libGL ]);
      linkedFor = pkgs: [ ];
    in
    {
      packages = forAll (pkgs:
        let
          qtEnv = qtEnvFor pkgs;
          cargoDeps = pkgs.rustPlatform.importCargoLock { lockFile = ./Cargo.lock; };
          src = pkgs.lib.cleanSourceWith {
            src = ./.;
            filter = path: type: !(pkgs.lib.hasInfix "/target" path) && baseNameOf path != ".qt-env" && baseNameOf path != "result";
          };
          persistentCargo = name: cargoArgs: ''
            runHook preBuild
            workDir=$TMPDIR/cargo-nix
            if [ -w /var/tmp/cargo-nix ]; then
              workDir=/var/tmp/cargo-nix/${name}
            fi
            sed -i "s|^directory = .*|directory = \"${cargoDeps}\"|" "$NIX_BUILD_TOP/.cargo/config.toml"
            (
              umask 000
              mkdir -p "$workDir/src" "$workDir/target"
              touch "$workDir"
              rsync -rc --no-times --no-perms --chmod=a+rwX --delete ./ "$workDir/src/"
              export NIX_ENFORCE_PURITY=0
              cd "$workDir/src"
              rm -rf "$workDir/target/cxxqt"
              CARGO_HOME="$NIX_BUILD_TOP/.cargo" CARGO_TARGET_DIR="$workDir/target" \
                cargo build ${cargoArgs} --offline --locked -j "$NIX_BUILD_CORES"
              find "$workDir/target" -mindepth 1 -user "$(id -u)" ! -perm -o+w -exec chmod a+rwX {} + 2>/dev/null || true
            )
            ln -sfn "$workDir/target" target
            runHook postBuild
          '';
          whitesurIcons = pkgs.runCommand "latch-whitesur-icons" { } ''
            mkdir -p $out/share/icons
            for t in WhiteSur WhiteSur-dark WhiteSur-light; do
              ln -s ${pkgs.whitesur-icon-theme}/share/icons/$t $out/share/icons/$t
            done
          '';
          latch = pkgs.rustPlatform.buildRustPackage {
            pname = "latch";
            version = (pkgs.lib.importTOML ./Cargo.toml).package.version;
            inherit src cargoDeps;
            nativeBuildInputs = [ pkgs.pkg-config pkgs.qt6.wrapQtAppsHook pkgs.qt6.qtbase pkgs.rsync pkgs.makeWrapper pkgs.python3 ];
            buildInputs = qtFor pkgs ++ [ qtEnv pkgs.libGL ] ++ linkedFor pkgs;
            env.QMAKE = "${qtEnv}/bin/qmake";
            preBuild = ''
              export QMAKE=${qtEnv}/bin/qmake
            '';
            buildPhase = persistentCargo "latch" "--release -p latch -p latch-proxy -p latch-cli";
            installPhase = ''
              runHook preInstall
              install -Dm755 target/release/latch $out/bin/latch
              install -Dm755 target/release/latch-proxy $out/bin/latch-proxy
              install -Dm755 target/release/latch-cli $out/bin/latch-cli
              install -Dm644 icons/latch.svg $out/share/icons/hicolor/scalable/apps/latch.svg
              for f in icons/tray/*.svg; do install -Dm644 "$f" $out/share/icons/hicolor/scalable/status/$(basename "$f"); done
              ${pkgs.gtk3}/bin/gtk-update-icon-cache -f -t $out/share/icons/hicolor
              install -Dm644 data/polkit/io.github.benwbooth.latch.policy $out/share/polkit-1/actions/io.github.benwbooth.latch.policy
              python3 extension/build.py
              mkdir -p $out/share/latch/extension
              cp -r extension/background.js extension/content.js extension/popup.* extension/options.* extension/install.html extension/manifest.json extension/icons extension/vendor extension/dist $out/share/latch/extension/
              install -Dm644 data/latch.desktop $out/share/applications/latch.desktop
              runHook postInstall
            '';
            doCheck = false;
            dontWrapQtApps = true;
            postFixup = ''
              wrapQtApp $out/bin/latch \
                --suffix PATH : ${pkgs.rclone}/bin \
                --set-default LATCH_FONT_DIR ${pkgs.inter}/share/fonts/truetype \
                --suffix XDG_DATA_DIRS : ${whitesurIcons}/share
            '';
            meta = {
              description = "Cross-platform KeePass-compatible password manager with native cloud sync";
              homepage = "https://github.com/benwbooth/latch";
              license = pkgs.lib.licenses.mit;
              mainProgram = "latch";
              platforms = pkgs.lib.platforms.linux;
            };
          };
          latch-cli = pkgs.rustPlatform.buildRustPackage {
            pname = "latch-cli";
            version = (pkgs.lib.importTOML ./Cargo.toml).package.version;
            inherit src cargoDeps;
            buildAndTestSubdir = ".";
            cargoBuildFlags = [ "-p" "latch-cli" ];
            doCheck = false;
            meta = {
              description = "Zero-dependency CLI for Latch KeePass (.kdbx) vaults";
              homepage = "https://github.com/benwbooth/latch";
              license = pkgs.lib.licenses.mit;
              mainProgram = "latch-cli";
              platforms = pkgs.lib.platforms.unix;
            };
          };
        in
        { default = latch; inherit latch latch-cli; });

      apps = forAll (pkgs: {
        default = { type = "app"; program = "${self.packages.${pkgs.system}.default}/bin/latch"; };
        latch-cli = { type = "app"; program = "${self.packages.${pkgs.system}.latch-cli}/bin/latch-cli"; };
      });

      devShells = forAll (pkgs:
        let qtEnv = qtEnvFor pkgs; in
        {
          default = pkgs.mkShell {
            packages = [ pkgs.cargo pkgs.rustc pkgs.clippy pkgs.rustfmt pkgs.pkg-config qtEnv pkgs.libGL pkgs.git pkgs.imagemagick pkgs.xvfb-run pkgs.rclone ];
            buildInputs = linkedFor pkgs;
            QMAKE = "${qtEnv}/bin/qmake";
            "CARGO_TARGET_${pkgs.stdenv.hostPlatform.rust.cargoEnvVarTarget}_LINKER" = "cc";
            shellHook = ''
              if [ -f Cargo.toml ] && grep -q '^name = "latch"' Cargo.toml; then
                ln -sfn ${qtEnv} .qt-env
              fi
              export NIX_LDFLAGS="''${NIX_LDFLAGS//"-rpath $out/lib"/}"
              export LATCH_FONT_DIR=''${LATCH_FONT_DIR:-${pkgs.inter}/share/fonts/truetype}
              export XDG_DATA_DIRS="${pkgs.whitesur-icon-theme}/share:''${XDG_DATA_DIRS:-}"
            '';
          };
        });
    };
}
