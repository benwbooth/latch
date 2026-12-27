import QtQuick
import QtQuick.Controls.Basic

// Check Logins: the Latch browser extension signs in to each entry's site in
// a window of its own and reports what happened (core/src/login_check.rs).
Popup {
    id: lc
    property var win
    // From Latch: {running, total, done, current, results: [...]}
    property var state: ({ running: false, total: 0, done: 0, current: null, results: [] })
    property int scope: 0          // 0: entries in the list, 1: all entries
    property bool includeSensitive: false
    property bool onlyUnchecked: false
    // "all", "problems", "worked", or one result ("rejected", "unreachable", …)
    property string resultFilter: "problems"
    property real startedAt: 0
    property var sensitive: ({})
    // Seconds a started run has waited for the extension (ticks while open).
    property real waitStart: 0
    property int waited: 0
    onStateChanged: if (state.running && state.done === 0 && waitStart === 0) waitStart = Date.now() - (state.waitingSecs || 0) * 1000
    Timer {
        interval: 1000; repeat: true
        running: lc.visible && lc.state.running && lc.state.done === 0
        onTriggered: lc.waited = Math.floor((Date.now() - lc.waitStart) / 1000)
    }
    property var lastMoved: []
    // Results unticked for the bulk move (uuid -> true); a new filter starts all ticked.
    property var excluded: ({})
    onResultFilterChanged: excluded = ({})
    readonly property var picked: shown.filter(r => !excluded[r.uuid])
    function toggle(uuid) {
        const m = Object.assign({}, excluded)
        if (m[uuid]) delete m[uuid]
        else m[uuid] = true
        excluded = m
    }
    function setAll(on) {
        const m = {}
        if (!on) for (const r of shown) m[r.uuid] = true
        excluded = m
    }     // the last bulk move, for Undo here (the toast is behind this sheet)   // uuid -> true: banking, finance, government

    readonly property var labels: ({
        "ok": "Signed in",
        "needs-2fa": "Asked for 2FA",
        "rejected": "Password rejected",
        "captcha": "CAPTCHA",
        "no-form": "No login form",
        "unclear": "Unclear",
        "unreachable": "Site unreachable",
        "skipped": "Skipped"
    })
    readonly property var tips: ({
        "ok": "The login form went away after signing in.",
        "needs-2fa": "The site asked for a verification code, so the password was most likely right.",
        "rejected": "The site said the username or password is wrong.",
        "captcha": "The site wants a CAPTCHA solved. Check this one by hand.",
        "no-form": "No login form on the page: you may be signed in already, or the login page moved.",
        "unclear": "The login form was still there afterwards, with no error message.",
        "unreachable": "The site didn't load: it may be gone or down.",
        "skipped": "Nothing to try: no website address or no password."
    })
    function good(s) { return s === "ok" || s === "needs-2fa" }
    function color(s) {
        if (good(s)) return "#30d158"
        if (s === "rejected" || s === "unreachable") return Theme.danger
        if (s === "skipped") return Theme.fgTertiary
        return "#ff9f0a"
    }
    // Results for entries still in the vault (not moved to the Recycle Bin since).
    readonly property var live: {
        const present = {}
        for (const e of (win.entries || [])) if (!e.in_recycle_bin) present[e.uuid] = true
        return (state.results || []).filter(r => present[r.uuid])
    }
    function matches(r, key) {
        return key === "all" ? true : key === "problems" ? !good(r.status) : key === "worked" ? good(r.status) : r.status === key
    }
    readonly property var shown: live.filter(r => matches(r, resultFilter))
    readonly property var filterOptions: {
        const out = []
        const add = (key, text) => {
            const n = live.filter(r => matches(r, key)).length
            if (n > 0 || key === "all" || key === resultFilter) out.push({ key: key, text: text + " (" + n + ")" })
        }
        add("all", "All results")
        add("problems", "All problems")
        add("worked", "All that worked")
        for (const k of ["rejected", "unreachable", "no-form", "unclear", "captcha", "skipped", "needs-2fa", "ok"])
            add(k, labels[k])
        return out
    }
    function moveShownToBin() {
        const list = picked.slice()
        if (!list.length) return
        const names = list.slice(0, 5).map(r => r.title || r.url).join(", ")
        const more = list.length > 5 ? " and " + (list.length - 5) + " more" : ""
        win.confirmSheet(
            "Move " + list.length + (list.length === 1 ? " entry" : " entries") + " to the Recycle Bin?",
            names + more + ". You can restore them from the Recycle Bin.",
            "Move to Recycle Bin",
            () => win.api("delete_entries", { uuids: list.map(r => r.uuid) }, res => {
                const moved = res.moved || []
                lc.lastMoved = moved
                win.toast.show("Moved " + moved.length + (moved.length === 1 ? " entry" : " entries") + " to the Recycle Bin.",
                    [{ text: "Undo", tip: "Put them all back where they were",
                       run: () => win.api("restore_entries", { uuids: moved }, () => {}) }])
            }, err => win.toast.show("Couldn't move them: " + err, [], true)))
    }
    readonly property var checkedUuids: {
        const m = {}
        for (const r of (state.results || [])) m[r.uuid] = true
        return m
    }
    function candidates() {
        const base = scope === 0 ? (win.filteredEntries || []) : (win.entries || [])
        return base.filter(e => !e.in_recycle_bin && (!onlyUnchecked || !checkedUuids[e.uuid]))
    }
    // What a run will actually check: banking and government left out unless included.
    readonly property var willCheck: {
        const s = sensitive, inc = includeSensitive
        return candidates().filter(e => inc || !s[e.uuid])
    }
    readonly property int leftOut: candidates().length - willCheck.length

    Connections {
        target: lc.win
        function onUnlockedChanged() { if (!lc.win.unlocked) lc.close() }
    }
    parent: Overlay.overlay
    modal: true
    focus: true
    width: Math.min(parent ? parent.width - 40 : 900, 900)
    height: Math.min(parent ? parent.height - 40 : 760, 800)
    anchors.centerIn: Overlay.overlay
    padding: 20
    closePolicy: Popup.CloseOnEscape
    background: GlassPanel { tint: Theme.glassMenu; radius: Theme.windowRadius }

    onClosed: lastMoved = []
    function openSheet() {
        win.api("login_check_state", {}, s => { lc.state = s })
        win.api("login_check_sensitive", {}, r => {
            const m = {}
            for (const u of (r.uuids || [])) m[u] = true
            lc.sensitive = m
        })
        open()
    }
    function start() {
        const uuids = willCheck.map(e => e.uuid)
        waitStart = Date.now(); waited = 0
        win.api("login_check_start", { uuids: uuids, include_sensitive: includeSensitive }, r => {
            startedAt = Date.now()
            win.toast.show("Checking " + r.count + (r.count === 1 ? " login" : " logins") + " in your browser.")
        }, err => win.toast.show(err, [], true))
    }

    contentItem: Rectangle {
        color: Theme.window
        Column {
            id: heading
            width: parent.width
            spacing: 8
            GLabel { text: "Check Logins"; font.pixelSize: Theme.large; font.bold: true }
            GLabel {
                width: parent.width; wrapMode: Text.WordWrap; elide: Text.ElideNone; color: Theme.fgSecondary
                text: "The Latch browser extension opens each login page in a separate browser window, fills in the saved username and password, presses Sign In, and notes what happened. Some sites email you about a new sign-in. Sites that ask for a 2FA code or a CAPTCHA are left for you."
            }

            // Choosing what to check
            Column {
                width: parent.width
                spacing: 8
                visible: !lc.state.running
                Segmented {
                    model: [
                        { text: "Entries in the list (" + (lc.win.filteredEntries || []).length + ")", tip: "The entries the main list shows now: pick a group or search first to narrow it." },
                        { text: "All entries (" + (lc.win.entries || []).filter(e => !e.in_recycle_bin).length + ")" }
                    ]
                    current: lc.scope
                    onPicked: i => lc.scope = i
                }
                GCheck {
                    text: "Include banking, payment, investment and government sites" + (lc.leftOut > 0 ? " (" + lc.leftOut + " left out)" : "")
                    tip: "Left out by default: a burst of automated sign-ins can lock these accounts or set off fraud checks."
                    checked: lc.includeSensitive
                    onToggled: lc.includeSensitive = checked
                }
                GCheck {
                    text: "Only entries not checked before"
                    checked: lc.onlyUnchecked
                    onToggled: lc.onlyUnchecked = checked
                }
            }

            // A run the extension didn't pick up, or couldn't run.
            Rectangle {
                width: parent.width
                visible: lc.state.running && lc.state.done === 0 && !lc.state.current && (!!lc.state.error || lc.waited >= 20)
                height: visible ? stuck.implicitHeight + 20 : 0
                radius: Theme.radius
                color: Qt.rgba(1, 0.62, 0.04, 0.14)
                Column {
                    id: stuck
                    x: 12; y: 10
                    width: parent.width - 24
                    spacing: 8
                    GLabel {
                        width: parent.width; wrapMode: Text.WordWrap; elide: Text.ElideNone
                        text: lc.state.error
                            ? "The browser extension couldn't start: " + lc.state.error
                            : "The browser extension hasn't started yet. In Brave, open brave://extensions and press the reload arrow on Latch Browser, then press Open Again."
                    }
                    PushButton {
                        text: "Open Again"
                        tip: "Sends the start signal to your browser again"
                        onClicked: lc.win.api("login_check_retrigger", {}, () => { lc.waited = 0; lc.waitStart = Date.now() })
                    }
                }
            }

            // Progress
            Row {
                spacing: 12
                visible: lc.state.running
                BusyDots { anchors.verticalCenter: parent.verticalCenter }
                GLabel {
                    anchors.verticalCenter: parent.verticalCenter
                    text: lc.state.done === 0 && !lc.state.current
                        ? "Waiting for the browser extension… (Latch Browser must be installed and connected)"
                        : "Checked " + lc.state.done + " of " + lc.state.total + (lc.state.current ? " · now: " + lc.state.current : "")
                }
            }

            Item { width: 1; height: 4 }
            Row {
                spacing: 12
                GLabel { anchors.verticalCenter: parent.verticalCenter; text: "Show:" }
                GCombo {
                    width: 260
                    tip: "Pick one kind of result, for example Site unreachable, to review or remove just those."
                    model: lc.filterOptions.map(o => o.text)
                    currentIndex: Math.max(0, lc.filterOptions.findIndex(o => o.key === lc.resultFilter))
                    onActivated: i => lc.resultFilter = lc.filterOptions[i].key
                }
                GLabel {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: lc.shown.length > 0
                    color: Theme.fgSecondary
                    text: lc.picked.length + " of " + lc.shown.length + " ticked"
                }
                GButton {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: lc.shown.length > 0
                    text: "Tick All"
                    tip: "Tick every result listed"
                    onClicked: lc.setAll(true)
                }
                GButton {
                    anchors.verticalCenter: parent.verticalCenter
                    visible: lc.shown.length > 0
                    text: "Untick All"
                    tip: "Untick every result, then tick just the ones to remove"
                    onClicked: lc.setAll(false)
                }
            }
        }

        ListView {
            id: results
            anchors.top: heading.bottom; anchors.topMargin: 10
            anchors.left: parent.left; anchors.right: parent.right
            anchors.bottom: footer.top; anchors.bottomMargin: 14
            clip: true
            spacing: 2
            model: lc.shown
            ScrollBar.vertical: GScrollBar {}
            delegate: Rectangle {
                id: rowItem
                required property var modelData
                required property int index
                width: results.width
                height: Math.round(46 * Theme.pt)
                radius: Theme.radius
                color: rma.containsMouse ? Theme.hover : index % 2 ? Theme.rowAlt : "transparent"
                GCheck {
                    id: tick
                    x: 6; anchors.verticalCenter: parent.verticalCenter
                    z: 2
                    checked: !lc.excluded[rowItem.modelData.uuid]
                    onToggled: lc.toggle(rowItem.modelData.uuid)
                }
                Rectangle {
                    id: dot
                    anchors.left: tick.right; anchors.leftMargin: 4
                    anchors.verticalCenter: parent.verticalCenter
                    width: 9; height: 9; radius: 4.5
                    color: lc.color(rowItem.modelData.status)
                }
                Column {
                    anchors.left: dot.right; anchors.leftMargin: 10
                    anchors.right: showBtn.left; anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    GLabel { width: parent.width; text: rowItem.modelData.title || rowItem.modelData.url; font.weight: Font.DemiBold }
                    GLabel { width: parent.width; text: rowItem.modelData.detail || rowItem.modelData.url; color: Theme.fgSecondary; font.pixelSize: Theme.small }
                }
                GButton {
                    id: showBtn
                    z: 2
                    anchors.right: statusLabel.left; anchors.rightMargin: 10
                    anchors.verticalCenter: parent.verticalCenter
                    visible: rma.containsMouse || hovered
                    text: "Show"
                    tip: "Show this entry in the main list"
                    onClicked: {
                        lc.win.filterKind = "all"; lc.win.filterGroupUuid = ""; lc.win.searchQuery = ""
                        lc.win.selectedUuid = rowItem.modelData.uuid
                        lc.close()
                    }
                }
                GLabel {
                    id: statusLabel
                    anchors.right: parent.right; anchors.rightMargin: 12
                    anchors.verticalCenter: parent.verticalCenter
                    text: lc.labels[rowItem.modelData.status] || rowItem.modelData.status
                    color: lc.color(rowItem.modelData.status)
                }
                MouseArea {
                    id: rma
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: lc.toggle(rowItem.modelData.uuid)
                }
                GTip { visible: rma.containsMouse && !showBtn.hovered; text: (lc.tips[rowItem.modelData.status] || "") + "  Click to tick or untick." }
            }
            EmptyState {
                anchors.centerIn: parent
                visible: lc.shown.length === 0
                width: parent.width * 0.7
                icon: "dialog-password"
                title: (lc.state.results || []).length === 0 ? "No logins checked yet" : lc.resultFilter === "problems" ? "No problems found" : "Nothing here"
                detail: (lc.state.results || []).length === 0 ? "Choose which entries to check, then press Check." : ""
            }
        }

        PushButton {
            id: bulkBtn
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            visible: !lc.state.running && lc.shown.length > 0
            enabled: lc.picked.length > 0
            destructive: true
            text: "Move " + lc.picked.length + " Ticked " + (lc.picked.length === 1 ? "Entry" : "Entries") + " to Recycle Bin…"
            tip: "Moves the ticked entries to the Recycle Bin (you can restore them). Careful with \"No login form\": that includes sites you're simply signed in to already."
            onClicked: lc.moveShownToBin()
        }
        PushButton {
            anchors.bottom: parent.bottom
            anchors.left: parent.left
            anchors.leftMargin: bulkBtn.visible ? bulkBtn.width + 10 : 0
            visible: !lc.state.running && lc.lastMoved.length > 0
            text: "Undo Move (" + lc.lastMoved.length + ")"
            tip: "Put the entries you just moved back where they were."
            onClicked: lc.win.api("restore_entries", { uuids: lc.lastMoved }, () => { lc.lastMoved = [] },
                                  err => lc.win.toast.show("Couldn't restore them: " + err, [], true))
        }
        Row {
            id: footer
            anchors.bottom: parent.bottom
            anchors.right: parent.right
            spacing: 10
            PushButton {
                visible: !lc.state.running
                text: "Check " + lc.willCheck.length + (lc.willCheck.length === 1 ? " Login" : " Logins")
                tip: "Banking and government sites are left out unless included above."
                enabled: lc.willCheck.length > 0
                onClicked: lc.start()
            }
            PushButton {
                visible: lc.state.running
                text: "Stop"
                destructive: true
                onClicked: lc.win.api("login_check_stop", {}, () => {})
            }
            PushButton { text: "Done"; primary: true; onClicked: lc.close() }
        }
    }
}
