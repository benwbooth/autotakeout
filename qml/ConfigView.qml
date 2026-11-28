import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

// Configuration editor for ~/.config/autotakeout/config.json + run preferences.
Item {
    id: cv
    property var win
    property bool saving: false

    function syncFields() {
        const c = cv.win.cfg || {}
        const s = cv.win.appSettings || {}
        const prods = c.products || ["Google Photos", "Mail", "Drive"]
        photosCheck.checked = prods.indexOf("Google Photos") >= 0
        mailCheck.checked = prods.indexOf("Mail") >= 0
        driveCheck.checked = prods.indexOf("Drive") >= 0

        credField.text = c.credentials || ""
        browserField.text = c.browser || ""
        profileField.text = c.profile || ""
        rawField.text = c.raw || "data/raw"
        mergedField.text = c.merged || "data/merged"

        b2BucketField.text = c.b2_bucket || ""
        b2PrefixField.text = c.b2_prefix || "autotakeout-restic"
        resticRepoField.text = c.restic_repo || ""
        resticPwField.text = c.restic_password_file || ""

        resticSwitch.checked = s.restic_enabled !== false
        verifySwitch.checked = s.verify_restic !== false
        fullCheckSwitch.checked = s.restic_full_check === true
        subsetField.text = s.restic_check_subset || "1%"
        sampleField.text = String(s.restic_sample_count !== undefined ? s.restic_sample_count : 5)

        const bk = s.backup_backend || "auto"
        backendSeg.current = bk === "direct" ? 1 : 0
        const repos = (cv.win.cairnInfo && cv.win.cairnInfo.repos) ? cv.win.cairnInfo.repos : []
        const wantRepo = s.cairn_repo_id || (cv.win.cairnInfo ? cv.win.cairnInfo.effective_repo_id : "") || ""
        const rIdx = repos.findIndex(r => r.id === wantRepo)
        cairnRepoCombo.currentIndex = rIdx >= 0 ? rIdx : 0

        pollField.text = String(s.poll_seconds || 300)
        createExportSwitch.checked = s.create_export !== false
        const dlModes = ["auto", "browser", "aria2c", "curl"]
        const idx = dlModes.indexOf(s.downloader || "auto")
        dlCombo.currentIndex = idx >= 0 ? idx : 0
    }

    onVisibleChanged: if (visible) syncFields()
    Connections {
        target: cv.win
        function onStatusChanged() { if (cv.visible && !cv.saving) cv.syncFields() }
    }

    function saveAll() {
        const products = []
        if (photosCheck.checked) products.push("Google Photos")
        if (mailCheck.checked) products.push("Mail")
        if (driveCheck.checked) products.push("Drive")
        if (products.length === 0) {
            cv.win.toast.show("Select at least one Google Takeout product", [], true)
            return
        }

        saving = true
        const cfgPayload = {
            credentials: credField.text.trim(),
            token: (cv.win.cfg || {}).token || "",
            browser: browserField.text.trim(),
            profile: profileField.text.trim(),
            raw: rawField.text.trim() || "data/raw",
            merged: mergedField.text.trim() || "data/merged",
            products: products,
            restic_repo: resticRepoField.text.trim(),
            restic_password_file: resticPwField.text.trim(),
            b2_bucket: b2BucketField.text.trim(),
            b2_prefix: b2PrefixField.text.trim() || "autotakeout-restic"
        }

        const dlModes = ["auto", "browser", "aria2c", "curl"]
        const repos = (cv.win.cairnInfo && cv.win.cairnInfo.repos) ? cv.win.cairnInfo.repos : []
        const pickedRepo = (repos[cairnRepoCombo.currentIndex] || {}).id || ""
        const settingsPayload = Object.assign({}, cv.win.appSettings, {
            restic_enabled: resticSwitch.checked,
            verify_restic: verifySwitch.checked,
            restic_full_check: fullCheckSwitch.checked,
            restic_check_subset: subsetField.text.trim() || "1%",
            restic_sample_count: Math.max(0, parseInt(sampleField.text) || 5),
            backup_backend: backendSeg.current === 1 ? "direct" : "cairn",
            cairn_repo_id: pickedRepo,
            poll_seconds: Math.max(30, parseInt(pollField.text) || 300),
            create_export: createExportSwitch.checked,
            downloader: dlModes[dlCombo.currentIndex] || "auto"
        })

        cv.win.api("save_config", { config: cfgPayload }, () => {
            cv.win.api("save_settings", { settings: settingsPayload }, () => {
                cv.saving = false
                cv.win.toast.show("Configuration saved")
            }, err => {
                cv.saving = false
                cv.win.toast.show(err, [], true)
            })
        }, err => {
            cv.saving = false
            cv.win.toast.show(err, [], true)
        })
    }

    Flickable {
        id: flick
        anchors.fill: parent
        contentWidth: width
        contentHeight: body.implicitHeight + 36
        clip: true
        ScrollBar.vertical: GScrollBar {}
        KineticWheel { flickable: flick }

        ColumnLayout {
            id: body
            x: 24; y: 18
            width: Math.max(360, flick.width - 48)
            spacing: 18

            // Header
            RowLayout {
                Layout.fillWidth: true
                spacing: 10
                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2
                    GLabel { text: "Configuration"; font.pixelSize: Theme.large; font.weight: Font.DemiBold }
                    GLabel { font.pixelSize: Theme.small; color: Theme.fgSecondary; text: "Shared with autotakeout.py at " + (cv.win.envInfo.config_file || "~/.config/autotakeout/config.json") }
                }
                PushButton {
                    text: "Reload"
                    onClicked: { cv.win.at.refresh(); cv.syncFields() }
                }
                PushButton {
                    text: cv.saving ? "Saving…" : "Save Changes"
                    primary: true
                    enabled: !cv.saving
                    onClicked: cv.saveAll()
                }
            }

            // Takeout Products
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: prodCol.implicitHeight + 24
                radius: Theme.glassRadius
                color: Theme.field
                border.color: Theme.separator
                ColumnLayout {
                    id: prodCol
                    anchors.fill: parent; anchors.margins: 14; spacing: 10
                    GLabel { text: "Google Takeout Products"; font.weight: Font.DemiBold }
                    RowLayout {
                        Layout.fillWidth: true; spacing: 24
                        GCheck { id: photosCheck; text: "Google Photos" }
                        GCheck { id: mailCheck; text: "Gmail / Mail" }
                        GCheck { id: driveCheck; text: "Google Drive" }
                        Item { Layout.fillWidth: true }
                    }
                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separator }
                    RowLayout {
                        Layout.fillWidth: true; spacing: 12
                        ColumnLayout {
                            Layout.fillWidth: true; spacing: 1
                            GLabel { text: "Auto-create Takeout Export"; font.weight: Font.DemiBold }
                            GLabel { font.pixelSize: Theme.small; color: Theme.fgSecondary; text: "Automatically select products, choose .tgz + 50 GB, and create an export if none is ready." }
                        }
                        GSwitch { id: createExportSwitch }
                    }
                    RowLayout {
                        Layout.fillWidth: true; spacing: 12
                        ColumnLayout {
                            Layout.fillWidth: true; spacing: 2
                            GLabel { text: "Gmail Poll Interval (seconds)"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                            GField { id: pollField; Layout.fillWidth: true; placeholderText: "300" }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true; spacing: 2
                            GLabel { text: "Downloader Backend"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                            GCombo { id: dlCombo; Layout.fillWidth: true; model: ["auto", "browser", "aria2c", "curl"] }
                        }
                    }
                }
            }

            // Google & Browser
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: authCol.implicitHeight + 24
                radius: Theme.glassRadius
                color: Theme.field
                border.color: Theme.separator
                ColumnLayout {
                    id: authCol
                    anchors.fill: parent; anchors.margins: 14; spacing: 10
                    RowLayout {
                        Layout.fillWidth: true
                        GLabel { Layout.fillWidth: true; text: "Gmail OAuth & Browser"; font.weight: Font.DemiBold }
                        PushButton {
                            text: "Log In to Google…"
                            enabled: !cv.win.runState.active
                            onClicked: cv.win.startLogin()
                        }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true; spacing: 4
                        GLabel { text: "Gmail OAuth Client Secret JSON (client_secret_*.json)"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                        RowLayout {
                            Layout.fillWidth: true; spacing: 8
                            GField { id: credField; Layout.fillWidth: true; placeholderText: "~/Downloads/client_secret_....json" }
                            PushButton {
                                text: "Browse…"
                                onClicked: cv.win.pickFile(credField.text, "Choose Gmail OAuth Client Secret JSON", p => credField.text = p)
                            }
                        }
                        Flow {
                            visible: ((cv.win.envInfo.discovered_credentials) || []).length > 0 && credField.text === ""
                            Layout.fillWidth: true; spacing: 6
                            GLabel { text: "Found:"; font.pixelSize: Theme.caption; color: Theme.fgSecondary; height: 22; verticalAlignment: Text.AlignVCenter }
                            Repeater {
                                model: (cv.win.envInfo.discovered_credentials) || []
                                GButton {
                                    required property var modelData
                                    text: modelData.split("/").pop()
                                    tip: modelData
                                    onClicked: credField.text = modelData
                                }
                            }
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true; spacing: 8
                        ColumnLayout {
                            Layout.fillWidth: true; spacing: 4
                            GLabel { text: "Browser Executable (Brave / Chrome / Chromium)"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                            RowLayout {
                                Layout.fillWidth: true; spacing: 6
                                GField { id: browserField; Layout.fillWidth: true; placeholderText: "/usr/bin/brave" }
                                PushButton {
                                    text: "Browse…"
                                    onClicked: cv.win.pickFile(browserField.text, "Choose Browser Executable", p => browserField.text = p)
                                }
                            }
                        }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true; spacing: 4
                        GLabel { text: "Dedicated Browser Profile Directory"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                        RowLayout {
                            Layout.fillWidth: true; spacing: 6
                            GField { id: profileField; Layout.fillWidth: true; placeholderText: "~/.local/state/autotakeout/browser-profile" }
                            PushButton {
                                text: "Browse…"
                                onClicked: cv.win.pickFolder(profileField.text, p => profileField.text = p)
                            }
                        }
                    }
                }
            }

            // Local Storage
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: storeCol.implicitHeight + 24
                radius: Theme.glassRadius
                color: Theme.field
                border.color: Theme.separator
                ColumnLayout {
                    id: storeCol
                    anchors.fill: parent; anchors.margins: 14; spacing: 10
                    GLabel { text: "Local Storage Directories"; font.weight: Font.DemiBold }
                    ColumnLayout {
                        Layout.fillWidth: true; spacing: 4
                        GLabel { text: "Raw Downloaded Archives (.tgz)"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                        RowLayout {
                            Layout.fillWidth: true; spacing: 6
                            GField { id: rawField; Layout.fillWidth: true; placeholderText: "data/raw" }
                            PushButton { text: "Browse…"; onClicked: cv.win.pickFolder(rawField.text, p => rawField.text = p) }
                            GButton { iconName: "folder-open"; tip: "Open in Files"; onClicked: if (cv.win.envInfo.raw_dir) cv.win.at.openPath(cv.win.envInfo.raw_dir) }
                        }
                    }
                    ColumnLayout {
                        Layout.fillWidth: true; spacing: 4
                        GLabel { text: "Merged Extracted Output (Backed up by Restic)"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                        RowLayout {
                            Layout.fillWidth: true; spacing: 6
                            GField { id: mergedField; Layout.fillWidth: true; placeholderText: "data/merged" }
                            PushButton { text: "Browse…"; onClicked: cv.win.pickFolder(mergedField.text, p => mergedField.text = p) }
                            GButton { iconName: "folder-open"; tip: "Open in Files"; onClicked: if (cv.win.envInfo.merged_dir) cv.win.at.openPath(cv.win.envInfo.merged_dir) }
                        }
                    }
                }
            }

            // Cairn & Restic Backup Integration
            Rectangle {
                Layout.fillWidth: true
                implicitHeight: b2Col.implicitHeight + 24
                radius: Theme.glassRadius
                color: Theme.field
                border.color: Theme.separator
                ColumnLayout {
                    id: b2Col
                    anchors.fill: parent; anchors.margins: 14; spacing: 10
                    RowLayout {
                        Layout.fillWidth: true
                        ColumnLayout {
                            Layout.fillWidth: true; spacing: 1
                            GLabel { text: "Backup Destination (Cairn / Restic)"; font.weight: Font.DemiBold }
                            GLabel {
                                Layout.fillWidth: true
                                wrapMode: Text.WordWrap
                                elide: Text.ElideNone
                                font.pixelSize: Theme.small; color: Theme.fgSecondary
                                text: backendSeg.current === 0
                                      ? "Runs backups, integrity checks, and snapshot browsing natively through Cairn."
                                      : (cv.win.envInfo.b2_secrets_ok
                                         ? "Direct restic mode · B2 keys stored in ~/.local/state/autotakeout/secrets.json (0600)"
                                         : "Direct restic mode · No B2 application keys stored yet")
                            }
                        }
                        GSwitch { id: resticSwitch }
                    }

                    RowLayout {
                        Layout.fillWidth: true; spacing: 10
                        GLabel { text: "Backup Engine"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                        Item { Layout.fillWidth: true }
                        Segmented {
                            id: backendSeg
                            model: [
                                { text: "Cairn", tip: "Delegate backup, verification & snapshots to Cairn (Recommended)" },
                                { text: "Direct Restic", tip: "Run restic directly inside autotakeout.py" }
                            ]
                            onPicked: i => backendSeg.current = i
                        }
                    }

                    // Cairn repository & plan controls
                    ColumnLayout {
                        visible: backendSeg.current === 0
                        Layout.fillWidth: true; spacing: 8
                        RowLayout {
                            Layout.fillWidth: true; spacing: 8
                            ColumnLayout {
                                Layout.fillWidth: true; spacing: 4
                                GLabel { text: "Linked Cairn Repository"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                                GCombo {
                                    id: cairnRepoCombo
                                    Layout.fillWidth: true
                                    model: ((cv.win.cairnInfo && cv.win.cairnInfo.repos) || []).map(r => (r.name || r.id) + "  (" + r.uri + ")")
                                }
                            }
                            PushButton {
                                Layout.alignment: Qt.AlignBottom
                                text: "Open in Cairn"
                                enabled: cv.win.cairnInfo.available === true
                                onClicked: cv.win.openCairn("repo", cv.win.cairnInfo.effective_repo_id || "")
                            }
                        }
                        RowLayout {
                            Layout.fillWidth: true; spacing: 8
                            GLabel {
                                Layout.fillWidth: true
                                font.pixelSize: Theme.small
                                color: Theme.fgSecondary
                                text: cv.win.cairnInfo.effective_plan_name
                                      ? ("Linked Cairn Plan: " + cv.win.cairnInfo.effective_plan_name + " (" + cv.win.cairnInfo.effective_plan_id + ")")
                                      : "No \"Google Takeout\" plan in Cairn yet — click Create Plan or it will be created automatically on backup."
                            }
                            PushButton {
                                visible: !cv.win.cairnInfo.effective_plan_id && ((cv.win.cairnInfo && cv.win.cairnInfo.repos) || []).length > 0
                                text: "Create Plan in Cairn"
                                primary: true
                                onClicked: {
                                    const repos = (cv.win.cairnInfo && cv.win.cairnInfo.repos) || []
                                    const rid = (repos[cairnRepoCombo.currentIndex] || {}).id || ""
                                    cv.win.setupCairnPlan(rid)
                                }
                            }
                        }
                    }

                    // Direct B2/Restic fields (shown in Direct mode)
                    ColumnLayout {
                        visible: backendSeg.current === 1
                        Layout.fillWidth: true; spacing: 10
                        RowLayout {
                            Layout.fillWidth: true; spacing: 8
                            ColumnLayout {
                                Layout.fillWidth: true; spacing: 4
                                GLabel { text: "Backblaze B2 Bucket"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                                GField { id: b2BucketField; Layout.fillWidth: true; placeholderText: "my-unique-takeout-bucket" }
                            }
                            ColumnLayout {
                                Layout.fillWidth: true; spacing: 4
                                GLabel { text: "B2 Prefix"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                                GField { id: b2PrefixField; Layout.fillWidth: true; placeholderText: "autotakeout-restic" }
                            }
                            PushButton {
                                Layout.alignment: Qt.AlignBottom
                                text: cv.win.envInfo.b2_secrets_ok ? "Update B2 Keys…" : "Set B2 Keys…"
                                onClicked: cv.win.openB2Secrets()
                            }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true; spacing: 4
                            GLabel { text: "Restic Repository URI"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                            GField { id: resticRepoField; Layout.fillWidth: true; placeholderText: "b2:bucket:autotakeout-restic" }
                        }
                        ColumnLayout {
                            Layout.fillWidth: true; spacing: 4
                            GLabel { text: "Restic Password File"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                            RowLayout {
                                Layout.fillWidth: true; spacing: 6
                                GField { id: resticPwField; Layout.fillWidth: true; placeholderText: "~/.local/state/autotakeout/restic-password" }
                                PushButton { text: "Browse…"; onClicked: cv.win.pickFile(resticPwField.text, "Choose Restic Password File", p => resticPwField.text = p) }
                            }
                        }
                    }
                    Rectangle { Layout.fillWidth: true; height: 1; color: Theme.separator }
                    RowLayout {
                        Layout.fillWidth: true; spacing: 12
                        GCheck { id: verifySwitch; text: "Verify backup after upload" }
                        GCheck { id: fullCheckSwitch; text: "Full read-data check" }
                        Item { Layout.fillWidth: true }
                        GLabel { text: "Subset:"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                        GField { id: subsetField; width: 64; horizontalAlignment: Text.AlignHCenter }
                        GLabel { visible: backendSeg.current === 1; text: "Samples:"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
                        GField { visible: backendSeg.current === 1; id: sampleField; width: 54; horizontalAlignment: Text.AlignHCenter }
                    }
                }
            }
        }
    }
}
