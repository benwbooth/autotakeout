{
  description = "autotakeout: Google Takeout & restic backup GUI (Rust + cxx-qt) and uv script";

  # Same nixpkgs revision as cairn, grove, canopy, and latch so Autotakeout uses
  # the exact Qt build that Hearth's style and platform plugins target.
  inputs.nixpkgs.url = "github:NixOS/nixpkgs/ab5c18fdedfc8f9bbc9d773f10a540790e2787a7";

  outputs =
    inputs@{ self, nixpkgs, ... }:
    let
      systems = [
        "x86_64-linux"
        "aarch64-linux"
      ];
      forAll = f: nixpkgs.lib.genAttrs systems (system: f nixpkgs.legacyPackages.${system});
      inputPaths =
        builtins.concatStringsSep ":"
          (map (input: input.outPath) (builtins.attrValues (builtins.removeAttrs inputs [ "self" ])));
      qtFor = pkgs: with pkgs.qt6; [ qtbase qtdeclarative qtsvg qtwayland qtimageformats ];
      qtEnvFor = pkgs: pkgs.qt6.env "qt-autotakeout-${pkgs.qt6.qtbase.version}" ((builtins.tail (qtFor pkgs)) ++ [ pkgs.libGL ]);
      runtimeTools = pkgs:
        with pkgs;
        [
          aria2
          backblaze-b2
          curl
          docker-client
          gnutar
          restic
          rclone
          uv
        ]
        ++ pkgs.lib.optionals pkgs.stdenv.isLinux [
          fuse3
        ];
    in
    {
      packages = forAll (pkgs:
        let
          qtEnv = qtEnvFor pkgs;
          cargoDeps = pkgs.rustPlatform.importCargoLock { lockFile = ./Cargo.lock; };
          src = pkgs.lib.cleanSourceWith {
            src = ./.;
            filter = path: _type:
              !(pkgs.lib.hasInfix "/target" path)
              && !(pkgs.lib.hasInfix "/.venv" path)
              && !(pkgs.lib.hasInfix "/.direnv" path)
              && !(pkgs.lib.hasInfix "/__pycache__" path)
              && baseNameOf path != ".qt-env"
              && baseNameOf path != "result";
          };
          whitesurIcons = pkgs.runCommand "autotakeout-whitesur-icons" { } ''
            mkdir -p $out/share/icons
            for t in WhiteSur WhiteSur-dark WhiteSur-light; do
              ln -s ${pkgs.whitesur-icon-theme}/share/icons/$t $out/share/icons/$t
            done
          '';
          autotakeout = pkgs.rustPlatform.buildRustPackage {
            pname = "autotakeout";
            version = (pkgs.lib.importTOML ./Cargo.toml).package.version;
            inherit src cargoDeps;
            nativeBuildInputs = [
              pkgs.pkg-config
              pkgs.qt6.wrapQtAppsHook
              pkgs.qt6.qtbase
              pkgs.makeWrapper
            ];
            buildInputs = qtFor pkgs ++ [ qtEnv pkgs.libGL ];
            env.QMAKE = "${qtEnv}/bin/qmake";
            preBuild = ''
              export QMAKE=${qtEnv}/bin/qmake
            '';
            installPhase = ''
              runHook preInstall
              install -Dm755 target/release/autotakeout $out/bin/autotakeout
              install -Dm755 autotakeout.py $out/share/autotakeout/autotakeout.py
              install -Dm644 pyproject.toml $out/share/autotakeout/pyproject.toml
              install -Dm644 uv.lock $out/share/autotakeout/uv.lock
              install -Dm644 icons/autotakeout.svg $out/share/icons/hicolor/scalable/apps/autotakeout.svg
              ${pkgs.gtk3}/bin/gtk-update-icon-cache -f -t $out/share/icons/hicolor
              install -Dm644 data/autotakeout.desktop $out/share/applications/autotakeout.desktop
              runHook postInstall
            '';
            doCheck = false;
            dontWrapQtApps = true;
            postFixup = ''
              wrapQtApp $out/bin/autotakeout \
                --suffix PATH : ${pkgs.lib.makeBinPath (runtimeTools pkgs)} \
                --set-default AUTOTAKEOUT_SCRIPT_DIR $out/share/autotakeout \
                --set-default AUTOTAKEOUT_FONT_DIR ${pkgs.inter}/share/fonts/truetype \
                --suffix XDG_DATA_DIRS : ${whitesurIcons}/share
            '';
            meta = {
              description = "Google Takeout & restic backup GUI (Rust + Qt Quick)";
              license = pkgs.lib.licenses.mit;
              mainProgram = "autotakeout";
              platforms = pkgs.lib.platforms.linux;
            };
          };
        in
        {
          default = autotakeout;
          inherit autotakeout;
        });

      apps = forAll (pkgs: {
        default = {
          type = "app";
          program = "${self.packages.${pkgs.system}.default}/bin/autotakeout";
        };
      });

      devShells = forAll (pkgs:
        let
          qtEnv = qtEnvFor pkgs;
        in
        {
          default = pkgs.mkShell {
            FLAKE_INPUTS = inputPaths;
            packages =
              [
                pkgs.cargo
                pkgs.rustc
                pkgs.clippy
                pkgs.rustfmt
                pkgs.pkg-config
                qtEnv
                pkgs.libGL
                pkgs.git
                pkgs.xvfb-run
              ]
              ++ runtimeTools pkgs;
            QMAKE = "${qtEnv}/bin/qmake";
            "CARGO_TARGET_${pkgs.stdenv.hostPlatform.rust.cargoEnvVarTarget}_LINKER" = "cc";
            shellHook = ''
              if [ -f Cargo.toml ] && grep -q '^name = "autotakeout"' Cargo.toml; then
                ln -sfn ${qtEnv} .qt-env
              fi
              export NIX_LDFLAGS="''${NIX_LDFLAGS//"-rpath $out/lib"/}"
              export AUTOTAKEOUT_FONT_DIR=''${AUTOTAKEOUT_FONT_DIR:-${pkgs.inter}/share/fonts/truetype}
              export XDG_DATA_DIRS="${pkgs.whitesur-icon-theme}/share:''${XDG_DATA_DIRS:-}"
            '';
          };
        });
    };
}
