import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Window
import GlobalMenu
import Latch

// Latch main window: macOS 26 Tahoe / Grove liquid-glass chrome, global menu
// bar export for Hearth, 3-pane vault workspace, Unlock screen, and sheets.
ApplicationWindow {
    id: win
    flags: Qt.Window | Qt.FramelessWindowHint
    visible: wanted
    property bool wanted: latch.env("LATCH_BACKGROUND") === ""

    width: 1120
    height: 740
    minimumWidth: 780
    minimumHeight: 520
    title: unlocked ? ("Latch — " + vaultName) : "Latch"
    color: Theme.window

    onClosing: close => {
        if (settings.close_to_tray !== false && latch.env("LATCH_SCREENSHOT") === "") {
            close.accepted = false
            wanted = false
            if (unlocked && settings.lock_on_close !== false) api("lock_vault", {}, () => {})
        }
    }

    onVisibilityChanged: v => {
        if (v === Window.Minimized && settings.minimize_to_tray !== false && latch.env("LATCH_SCREENSHOT") === "") {
            wanted = false
        }
    }

    Latch {
        id: latch
        onActivateRequested: json => {
            let r = {}
            try { r = JSON.parse(json) || {} } catch (e) {}
            if (r.background) return
            if (r.autotype) { quickAutoType.openWith(r.search || "", r.mode || ""); return }
            if (r.open && !win.unlocked) unlockView.vaultPath = r.open
            win.bringToFront()
            if (r.quickUnlock && !win.unlocked) Qt.callLater(unlockView.quickUnlock)
        }
        onQuickAutotypeRequested: search => {
            quickAutoType.openWith(search)
        }
        onAssociationRequested: json => {
            let r = {}
            try { r = JSON.parse(json) || {} } catch (e) {}
            win.bringToFront()
            associationSheet.prompt(r)
        }
        onEvent: json => {
            let ev = {}
            try { ev = JSON.parse(json) || {} } catch (e) {}
            if (ev.type === "toast" && ev.message) toast.show(ev.message)
            else if (ev.type === "locked") {
                win.selectedUuid = ""
                win.editingEntry = false
                if (ev.reason === "inactivity") toast.show("Vault auto-locked after inactivity.")
            } else if (ev.type === "login_check") {
                loginCheckSheet.state = ev.state
            } else if (ev.type === "clipboard_cleared") {
                toast.show("Cleared secret from clipboard.")
            }
        }
    }

    // Aliases for child views
    readonly property var lt: latch
    readonly property alias toast: toast
    readonly property alias generatorSheet: generatorSheet
    readonly property alias cloudSyncSheet: cloudSyncSheet
    readonly property alias browserSheet: browserSheet
    readonly property alias autoTypeSheet: autoTypeSheet
    readonly property alias settingsSheet: settingsSheet
    readonly property alias createVaultSheet: createVaultSheet
    readonly property alias newGroupSheet: newGroupSheet

    // Reactive snapshot state
    readonly property var stateObj: { try { return JSON.parse(latch.stateJson || "{}") } catch (e) { return {} } }
    readonly property bool unlocked: latch.unlocked
    readonly property string vaultName: latch.vaultName || stateObj.vaultName || ""
    readonly property string syncStatus: latch.syncStatus || stateObj.syncStatus || "idle"
    readonly property var groupsTree: stateObj.groups || null
    readonly property var entries: stateObj.entries || []
    readonly property var associations: stateObj.associations || []
    readonly property var cloudLink: stateObj.cloudLink || null
    readonly property var settings: stateObj.settings || ({})
    readonly property bool portalAuthorized: stateObj.portalAuthorized === true

    // UI navigation state
    property string filterKind: "all" // all | favorites | totp | weak | group
    property string filterGroupUuid: ""
    property string searchQuery: ""
    property string selectedUuid: ""
    property bool editingEntry: false
    property bool sidebarShown: true

    readonly property var filteredEntries: {
        const q = searchQuery.trim().toLowerCase()
        const toks = q ? q.split(/\s+/).filter(Boolean) : []
        return entries.filter(e => {
            if (filterKind === "group") {
                if (e.group_uuid !== filterGroupUuid) return false
            } else {
                if (e.in_recycle_bin) return false
                if (filterKind === "favorites" && !e.favorite) return false
                if (filterKind === "totp" && !e.has_totp) return false
                if (filterKind === "weak" && ((e.password_strength || {}).score || 0) > 1) return false
            }
            if (toks.length > 0) {
                const hay = ((e.title || "") + " " + (e.username || "") + " " + (e.url || "") + " " + (e.notes || "") + " " + (e.tags || []).join(" ")).toLowerCase()
                return toks.every(t => hay.indexOf(t) >= 0)
            }
            return true
        })
    }

    readonly property var selectedEntry: entries.find(e => e.uuid === selectedUuid) || null

    onUnlockedChanged: {
        if (unlocked) quickAutoType.resumePending()
        if (unlocked && !selectedUuid && filteredEntries.length > 0) {
            selectedUuid = filteredEntries[0].uuid
        }
    }
    onFilteredEntriesChanged: {
        if (unlocked && !selectedUuid && filteredEntries.length > 0) {
            selectedUuid = filteredEntries[0].uuid
        }
    }

    Binding { target: Theme; property: "mode"; value: win.settings.appearance || "auto" }
    Connections { target: Theme; function onDarkChanged() { latch.setIconTheme(Theme.dark) } }

    Component.onCompleted: {
        try { Theme.hearth = JSON.parse(latch.env("LATCH_HEARTH") || "{}") || {} } catch (e) {}
        latch.setIconTheme(Theme.dark)
        latch.start()
        if (visible) Qt.callLater(globalMenu.attach)
        const shot = latch.env("LATCH_SCREENSHOT")
        if (shot) shotTimer.start()
    }

    Timer {
        id: shotTimer
        interval: 450
        onTriggered: {
            const shot = latch.env("LATCH_SCREENSHOT")
            if (shot) {
                latch.grabWindows(shot)
                latch.quitApp()
            }
        }
    }

    // Helper methods
    function bringToFront() {
        wanted = true
        if (visibility === Window.Minimized) showNormal()
        raise()
        requestActivate()
        if (!unlocked) Qt.callLater(unlockView.focusPrimary)
    }

    function preselectVaultPath(p) {
        unlockView.vaultPath = p
        bringToFront()
    }

    function api(cmd, args, done, failed) {
        Async.call(latch, k => latch.call(k, cmd, JSON.stringify(args || {})), r => {
            if (r && r.ok) {
                if (done) done(r.result)
            } else {
                const msg = (r && r.error) ? r.error : "Action failed."
                if (failed) failed(msg)
                else toast.show(msg)
            }
        })
    }

    function startNewEntry() {
        if (!unlocked) return
        entryDetail.beginEdit(null)
    }

    function syncNow() {
        api("cloud_sync_now", {}, () => {}, e => toast.show("Sync error: " + e))
    }

    function performAutoType(uuid, mode, done, failed, requireTarget) {
        api("autotype_entry", { uuid: uuid, mode: mode || "default", delay_ms: 350, require_target: requireTarget === true }, () => {
            if (done) done()
        }, e => {
            console.warn("Auto-Type failed:", e)
            if (failed) failed(e)
            else toast.show("Auto-Type failed: " + e, [], true)
        })
    }

    // Delete key, the entry menu and the detail pane's trash button all land
    // here. Outside the Recycle Bin it moves the entry there at once (Undo in
    // the toast); in the Recycle Bin, or with `permanent`, it asks first.
    function deleteEntry(e, permanent) {
        if (!e) return
        const perm = permanent === true || e.in_recycle_bin === true
        const list = filteredEntries || []
        const i = list.findIndex(x => x.uuid === e.uuid)
        const next = i < 0 ? null : (list[i + 1] || list[i - 1] || null)
        const done = () => {
            selectedUuid = next ? next.uuid : ""
            if (perm) toast.show("Deleted \"" + e.title + "\" permanently.")
            else toast.show("Moved \"" + e.title + "\" to the Recycle Bin.",
                [{ text: "Undo", tip: "Put it back where it was",
                   run: () => api("restore_entry", { uuid: e.uuid }, () => { selectedUuid = e.uuid }) }])
        }
        const go = () => api("delete_entry", { uuid: e.uuid, permanent: perm }, done,
                             err => toast.show("Couldn't delete: " + err, [], true))
        if (perm)
            confirmSheet("Delete \"" + e.title + "\" permanently?",
                "It will be erased from the vault and can't be restored.",
                "Delete Forever", go)
        else
            go()
    }

    function confirmSheet(title, message, okLabel, onOk) {
        confirmDlg.ask(title, message, okLabel, onOk)
    }

    // ---- Global Menu Bar (Hearth macOS-style top bar + ☰ hamburger fallback) ----
    readonly property var menuModel: [
        {
            title: "Latch",
            items: [
                { id: "settings", text: "Settings…", shortcut: "Ctrl+,", icon: "preferences-system" },
                { separator: true },
                { id: "lock", text: "Lock Vault", shortcut: "Ctrl+L", icon: "system-lock-screen", enabled: win.unlocked },
                { separator: true },
                { id: "quit", text: "Quit Latch", shortcut: "Ctrl+Q", icon: "application-exit" }
            ]
        },
        {
            title: "Vault",
            items: [
                { id: "new_vault", text: "New Vault…", icon: "document-new" },
                { id: "open_cloud", text: "Open from Cloud (Hearth / rclone)…", icon: "folder-cloud" },
                { separator: true },
                { id: "cloud", text: "Cloud Sync Settings…", icon: "folder-cloud", enabled: win.unlocked },
                { id: "sync_now", text: "Sync Cloud Now", shortcut: "Ctrl+S", icon: "view-refresh", enabled: win.unlocked && !!win.cloudLink },
                { separator: true },
                { id: "new_group", text: "New Group…", icon: "folder-new", enabled: win.unlocked },
                { separator: true },
                { id: "autotype_all", text: "Turn On Auto-Type for All Entries…", icon: "input-keyboard", enabled: win.unlocked },
                { id: "check_logins", text: "Check Logins…", icon: "security-medium", enabled: win.unlocked && win.stateObj.sampleMode !== true }
            ]
        },
        {
            title: "Entry",
            items: [
                { id: "new_entry", text: "New Entry", shortcut: "Ctrl+N", icon: "list-add", enabled: win.unlocked },
                { id: "edit_entry", text: "Edit Entry", shortcut: "Ctrl+E", icon: "document-edit", enabled: win.unlocked && !!win.selectedEntry },
                { id: "delete_entry", text: win.selectedEntry && win.selectedEntry.in_recycle_bin ? "Delete Permanently…" : "Move to Recycle Bin", shortcut: "Del", icon: "user-trash", enabled: win.unlocked && !!win.selectedEntry && !win.editingEntry },
                { separator: true },
                { id: "copy_user", text: "Copy Username", shortcut: "Ctrl+B", icon: "edit-copy", enabled: win.unlocked && !!win.selectedEntry },
                { id: "copy_pass", text: "Copy Password", shortcut: "Ctrl+C", icon: "edit-copy", enabled: win.unlocked && !!win.selectedEntry },
                { id: "copy_url", text: "Copy Website URL", shortcut: "Ctrl+U", icon: "edit-copy", enabled: win.unlocked && !!win.selectedEntry && (win.selectedEntry.url || "") !== "" },
                { id: "copy_totp", text: "Copy 2FA Code", shortcut: "Ctrl+T", icon: "clock", enabled: win.unlocked && !!win.selectedEntry && win.selectedEntry.has_totp === true },
                { separator: true },
                { id: "autotype_sel", text: "Perform Auto-Type", icon: "input-keyboard", enabled: win.unlocked && !!win.selectedEntry },
                { id: "quick_at", text: "Quick Auto-Type Picker…", shortcut: "Ctrl+Shift+A", icon: "input-keyboard", enabled: win.unlocked }
            ]
        },
        {
            title: "View",
            items: [
                { id: "toggle_sidebar", text: "Show Sidebar", checkable: true, checked: win.sidebarShown, icon: "sidebar-show", enabled: win.unlocked },
                { id: "focus_search", text: "Find in Vault", shortcut: "Ctrl+F", icon: "edit-find", enabled: win.unlocked },
                { separator: true },
                { id: "filter_all", text: "All Items", checkable: true, checked: win.filterKind === "all", icon: "view-list-icons", enabled: win.unlocked },
                { id: "filter_fav", text: "Favorites", checkable: true, checked: win.filterKind === "favorites", icon: "starred", enabled: win.unlocked },
                { id: "filter_totp", text: "2FA Codes", checkable: true, checked: win.filterKind === "totp", icon: "clock", enabled: win.unlocked },
                { id: "filter_weak", text: "Weak Passwords", checkable: true, checked: win.filterKind === "weak", icon: "security-low", enabled: win.unlocked }
            ]
        },
        {
            title: "Tools",
            items: [
                { id: "gen", text: "Password Generator…", shortcut: "Ctrl+G", icon: "view-refresh" },
                { separator: true },
                { id: "browser", text: "Browser Integration…", icon: "internet-web-browser" },
                { id: "autotype_cfg", text: "Global Hotkeys & Auto-Type…", icon: "input-keyboard" }
            ]
        }
    ]

    // Copy a field of the selected entry (menu, Ctrl+B/C/U/T) and say so,
    // naming the entry and when a secret leaves the clipboard.
    function copyField(kind) {
        const e = selectedEntry
        if (!unlocked || !e) return
        const name = e.title ? " for " + e.title : ""
        const clears = (settings.clipboard_clear_secs || 0) > 0
            ? " — clears in " + settings.clipboard_clear_secs + " s" : ""
        if (kind === "totp") {
            if (e.has_totp !== true) { toast.show("This entry has no 2FA code."); return }
            api("get_totp", { uuid: e.uuid }, res => {
                if (!res || !res.code) return
                latch.copySecret(res.code, true)
                toast.show("Copied 2FA code" + name + clears + ".")
            })
            return
        }
        const fields = {
            username: { value: e.username, secret: false, label: "username" },
            password: { value: e.password, secret: true, label: "password" },
            url: { value: e.url, secret: false, label: "website URL" }
        }
        const f = fields[kind]
        if (!f) return
        if (!f.value) { toast.show("This entry has no " + f.label + "."); return }
        latch.copySecret(f.value, f.secret)
        toast.show("Copied " + f.label + name + (f.secret ? clears : "") + ".")
    }
    // Ctrl+B/C/U/T from a focused text field: Ctrl+C copies the field's
    // selection when it has one, else the entry's password.
    function copyKey(event, field) {
        if (!(event.modifiers & Qt.ControlModifier) || (event.modifiers & (Qt.ShiftModifier | Qt.AltModifier | Qt.MetaModifier))) return
        const kind = { [Qt.Key_B]: "username", [Qt.Key_C]: "password", [Qt.Key_U]: "url", [Qt.Key_T]: "totp" }[event.key]
        if (!kind || !selectedEntry) return
        if (kind === "password" && field.selectedText !== "") return
        copyField(kind)
        event.accepted = true
    }

    function menuAction(id) {
        switch (id) {
            case "settings": settingsSheet.openSheet(); break
            case "cloud": cloudSyncSheet.openManage(); break
            case "open_cloud": cloudSyncSheet.openPullMode(); break
            case "browser": browserSheet.openSheet(); break
            case "autotype_cfg": autoTypeSheet.openSheet(); break
            case "lock": api("lock_vault", {}, () => {}); break
            case "quit": latch.quitApp(); break
            case "new_vault": createVaultSheet.openFresh(); break
            case "sync_now": syncNow(); break
            case "new_group": newGroupSheet.openFresh(); break
            case "autotype_all":
                confirmSheet("Turn On Auto-Type for All Entries?",
                    "Entries and groups with Auto-Type off get it turned on. KeePassium's iPhone AutoFill hides entries with Auto-Type off, and logins saved from the browser used to get it off.",
                    "Turn On", () => api("enable_autotype_all", {}, r => toast.show(r.changed > 0 ? "Turned Auto-Type on for " + r.changed + (r.changed === 1 ? " entry or group." : " entries and groups.") : "Every entry already has Auto-Type on."), e => toast.show("Couldn't change Auto-Type: " + e, [], true)))
                break
            case "new_entry": startNewEntry(); break
            case "check_logins": loginCheckSheet.openSheet(); break
            case "edit_entry": if (selectedEntry) entryDetail.beginEdit(selectedEntry); break
            case "delete_entry": deleteEntry(selectedEntry, false); break
            case "copy_user": copyField("username"); break
            case "copy_pass": copyField("password"); break
            case "copy_url": copyField("url"); break
            case "copy_totp": copyField("totp"); break
            case "autotype_sel": if (selectedEntry) performAutoType(selectedEntry.uuid, "default"); break
            case "quick_at": quickAutoType.openWith(""); break
            case "toggle_sidebar": sidebarShown = !sidebarShown; break
            case "focus_search": if (unlocked) entryList.focusSearch(); break
            case "filter_all": filterKind = "all"; filterGroupUuid = ""; break
            case "filter_fav": filterKind = "favorites"; filterGroupUuid = ""; break
            case "filter_totp": filterKind = "totp"; filterGroupUuid = ""; break
            case "filter_weak": filterKind = "weak"; filterGroupUuid = ""; break
            case "gen": generatorSheet.openStandalone(); break
        }
    }

    GlobalMenuBar {
        id: globalMenu
        window: win
        model: win.menuModel
        onTriggered: id => win.menuAction(id)
    }

    onVisibleChanged: if (visible) Qt.callLater(globalMenu.attach)

    // Keyboard shortcuts
    Shortcut { sequence: "Ctrl+N"; onActivated: win.startNewEntry() }
    Shortcut { sequence: "Ctrl+F"; onActivated: if (win.unlocked) entryList.focusSearch() }
    Shortcut { sequence: "Ctrl+L"; onActivated: if (win.unlocked) win.api("lock_vault", {}, () => {}) }
    Shortcut { sequence: "Ctrl+G"; onActivated: generatorSheet.openStandalone() }
    // Text fields keep Delete for themselves (they take the shortcut override).
    Shortcut { sequence: "Delete"; onActivated: if (win.unlocked && win.selectedEntry && !win.editingEntry) win.deleteEntry(win.selectedEntry, false) }
    Shortcut { sequence: "Shift+Delete"; onActivated: if (win.unlocked && win.selectedEntry && !win.editingEntry) win.deleteEntry(win.selectedEntry, true) }
    Shortcut { sequence: "Ctrl+E"; onActivated: if (win.unlocked && win.selectedEntry && !win.editingEntry) entryDetail.beginEdit(win.selectedEntry) }
    Shortcut { sequence: "Ctrl+B"; onActivated: win.copyField("username") }
    Shortcut { sequence: "Ctrl+C"; onActivated: win.copyField("password") }
    Shortcut { sequence: "Ctrl+U"; onActivated: win.copyField("url") }
    Shortcut { sequence: "Ctrl+T"; onActivated: win.copyField("totp") }
    Shortcut { sequence: "Ctrl+Shift+A"; onActivated: if (win.unlocked) quickAutoType.openWith("") }
    Shortcut { sequence: "Ctrl+,"; onActivated: settingsSheet.openSheet() }
    Shortcut { sequence: "Ctrl+Q"; onActivated: latch.quitApp() }

    // ---- Window Titlebar / Unified Toolbar (Grove / macOS 26 Tahoe) ----
    Column {
        anchors.fill: parent

        Rectangle {
            id: toolbar
            width: parent.width
            height: Theme.toolbarHeight
            color: Theme.toolbar

            ChromeTitleArea {
                anchors.fill: parent
                window: win
                menuDark: Theme.dark
                menuAccent: Theme.accent
            }

            // Left toolbar controls
            Row {
                anchors.left: parent.left
                anchors.leftMargin: 14
                anchors.verticalCenter: parent.verticalCenter
                spacing: 6

                GButton {
                    visible: win.unlocked
                    iconName: "sidebar-show|view-left-pane"
                    tip: "Toggle Sidebar"
                    onClicked: win.sidebarShown = !win.sidebarShown
                }
                GLabel {
                    anchors.verticalCenter: parent.verticalCenter
                    text: win.unlocked ? win.vaultName : "Latch"
                    font.bold: true
                    font.pixelSize: Theme.title
                }
                Rectangle {
                    visible: win.stateObj.sampleMode === true
                    anchors.verticalCenter: parent.verticalCenter
                    width: 60; height: 18; radius: 9
                    color: Qt.rgba(Theme.accent.r, Theme.accent.g, Theme.accent.b, 0.2)
                    GLabel { anchors.centerIn: parent; text: "SAMPLE"; font.pixelSize: 9; font.bold: true; color: Theme.accent }
                }
            }

            // Right toolbar actions + window chrome buttons
            Row {
                anchors.right: parent.right
                anchors.rightMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                spacing: 6

                GButton {
                    visible: win.unlocked
                    iconName: "view-refresh"
                    tip: "Password Generator (Ctrl+G)"
                    onClicked: generatorSheet.openStandalone()
                }
                GButton {
                    visible: win.unlocked
                    iconName: "folder-cloud"
                    tip: "Cloud Sync (Hearth Hub · rclone)"
                    onClicked: cloudSyncSheet.openManage()
                }
                GButton {
                    iconName: "internet-web-browser|globe"
                    tip: "Browser Integration (Latch & KeePassXC-Browser)"
                    onClicked: browserSheet.openSheet()
                }
                GButton {
                    iconName: "input-keyboard"
                    tip: "Global Hotkeys & RemoteDesktop Auto-Type"
                    onClicked: autoTypeSheet.openSheet()
                }
                GButton {
                    visible: win.unlocked
                    iconName: "system-lock-screen|object-locked"
                    tip: "Lock Vault (Ctrl+L)"
                    onClicked: win.api("lock_vault", {}, () => {})
                }
                GButton {
                    id: menuBtn
                    iconName: "open-menu|application-menu"
                    tip: "Menu"
                    onClicked: appMenu.openBelow(menuBtn)
                }
                Item { width: 4; height: 1 }
                ChromeButtons {
                    window: win
                    fg: Theme.fg
                    bg: Theme.toolbar
                }
            }

            Rectangle {
                anchors.left: parent.left; anchors.right: parent.right; anchors.bottom: parent.bottom
                height: 1; color: Theme.separator
            }
        }

        // Main body: UnlockView OR 3-pane Vault Workspace
        Item {
            width: parent.width
            height: parent.height - toolbar.height

            UnlockView {
                id: unlockView
                anchors.fill: parent
                visible: !win.unlocked
                win: win
            }

            Row {
                anchors.fill: parent
                visible: win.unlocked

                Sidebar {
                    id: sidebar
                    visible: win.sidebarShown
                    width: win.sidebarShown ? Math.min(Math.round(210 * Theme.pt), Math.round(parent.width * 0.23)) : 0
                    height: parent.height
                    win: win
                }

                EntryList {
                    id: entryList
                    width: Math.min(Math.round(275 * Theme.pt), Math.round(parent.width * 0.29))
                    height: parent.height
                    win: win
                }

                EntryDetail {
                    id: entryDetail
                    width: parent.width - sidebar.width - entryList.width
                    height: parent.height
                    win: win
                }
            }
        }
    }

    // Window resize edges for frameless window
    ChromeResizeEdges { window: win }

    // AppMenu popup
    AppMenu {
        id: appMenu
        model: win.menuModel
        dark: Theme.dark
        accent: Theme.accent
        iconUrl: (n, px) => Theme.iconUrl(n)
        popupType: Popup.Item
        onTriggered: id => win.menuAction(id)
    }

    // Sheets & Toast
    GeneratorSheet { id: generatorSheet; win: win }
    CloudSyncSheet { id: cloudSyncSheet; win: win }
    BrowserSheet { id: browserSheet; win: win }
    AutoTypeSheet { id: autoTypeSheet; win: win }
    SettingsSheet { id: settingsSheet; win: win }
    LoginCheckSheet { id: loginCheckSheet; win: win }
    CreateVaultSheet { id: createVaultSheet; win: win }
    NewGroupSheet { id: newGroupSheet; win: win }
    AssociationSheet { id: associationSheet; win: win }
    ConfirmSheet { id: confirmDlg }
    Toast {
        id: toast
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: 20
        z: 100
    }

    // Floating Quick Auto-Type picker window
    // Quick Auto-Type asked for while locked: unlock right away (fingerprint
    // when quick unlock is set up), then the picker opens by itself.
    function quickUnlockNow() {
        bringToFront()
        Qt.callLater(unlockView.quickUnlock)
    }

    QuickAutoTypeWindow { id: quickAutoType; win: win }
}
