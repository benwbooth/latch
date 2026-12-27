import QtQuick
import QtQuick.Controls.Basic

// Multi-style Password & Custom Pattern Generator Sheet with one-click presets
// and live entropy meter.
Sheet {
    id: gs
    property var win
    // 0: Random, 1: Passphrase, 2: Pronounceable, 3: PIN / Hex, 4: Pattern
    property int mode: 0
    property string generated: ""
    property var strength: ({ entropy_bits: 0, score: 0, label: "" })
    property var applyCallback: null

    // Random options
    property int pwLength: 20
    property bool useLower: true
    property bool useUpper: true
    property bool useDigits: true
    property bool useSymbols: true
    property bool excludeLookalikes: false
    property string customSymbols: ""
    property string excludeChars: ""

    // Passphrase options
    property int ppWords: 6
    property string ppSep: "-"
    property string ppCase: "title"
    property bool ppNum: true
    property bool ppSym: false

    // Pronounceable options
    property int prGroups: 3
    property int prGroupLen: 6
    property bool prCap: true
    property bool prDigit: true

    // PIN / Hex options
    property bool isHex: false
    property int pinHexLen: 6

    // Custom pattern
    property string patternText: "W-W-dddd-s"

    title: "Password Generator"
    width: Math.min(parent ? parent.width - 40 : 580, Math.round(540 * Theme.pt))

    function openStandalone() {
        applyCallback = null
        open()
        regenerate()
    }

    function openForApply(cb) {
        applyCallback = cb
        open()
        regenerate()
    }

    function applyPreset(name) {
        if (name === "strong") {
            mode = 0; pwLength = 24; useLower = true; useUpper = true; useDigits = true; useSymbols = true
            excludeLookalikes = false; customSymbols = ""; excludeChars = ""
        } else if (name === "legacy") {
            mode = 0; pwLength = 16; useLower = true; useUpper = true; useDigits = true; useSymbols = true
            excludeLookalikes = true; customSymbols = "!@#$%"; excludeChars = ""
        } else if (name === "phrase") {
            mode = 1; ppWords = 5; ppSep = "-"; ppCase = "title"; ppNum = true; ppSym = false
        } else if (name === "apple") {
            mode = 2; prGroups = 3; prGroupLen = 6; prCap = true; prDigit = true
        } else if (name === "pin") {
            mode = 3; isHex = false; pinHexLen = 6
        } else if (name === "hex256") {
            mode = 3; isHex = true; pinHexLen = 64
        }
        regenerate()
    }

    function regenerate() {
        if (mode === 0) {
            win.api("generate_password", {
                length: pwLength,
                lowercase: useLower,
                uppercase: useUpper,
                digits: useDigits,
                symbols: useSymbols,
                exclude_lookalikes: excludeLookalikes,
                ensure_every_group: true,
                custom_symbols: customSymbols,
                exclude_chars: excludeChars
            }, r => { gs.generated = r.password || ""; gs.strength = r.strength || {} })
        } else if (mode === 1) {
            win.api("generate_passphrase", {
                words: ppWords,
                separator: ppSep || "-",
                capitalize: ppCase === "title",
                word_case: ppCase,
                include_number: ppNum,
                include_symbol: ppSym
            }, r => { gs.generated = r.password || ""; gs.strength = r.strength || {} })
        } else if (mode === 2) {
            win.api("generate_pronounceable", {
                groups: prGroups,
                group_length: prGroupLen,
                separator: "-",
                capitalize: prCap,
                include_digit: prDigit
            }, r => { gs.generated = r.password || ""; gs.strength = r.strength || {} })
        } else if (mode === 3) {
            if (isHex) {
                win.api("generate_hex", { length: pinHexLen, uppercase: false }, r => { gs.generated = r.password || ""; gs.strength = r.strength || {} })
            } else {
                win.api("generate_pin", { length: pinHexLen }, r => { gs.generated = r.password || ""; gs.strength = r.strength || {} })
            }
        } else {
            win.api("generate_pattern", { pattern: patternText || "W-W-dddd-s" }, r => { gs.generated = r.password || ""; gs.strength = r.strength || {} })
        }
    }

    // Quick style presets
    Row {
        width: parent.width
        spacing: 6
        GLabel { text: "Presets:"; font.pixelSize: Theme.small; color: Theme.fgSecondary; anchors.verticalCenter: parent.verticalCenter }
        GButton { flat: false; height: 22; text: "Strong 24"; onClicked: gs.applyPreset("strong") }
        GButton { flat: false; height: 22; text: "Safe Web"; tip: "16 chars, no lookalikes, only !@#$%"; onClicked: gs.applyPreset("legacy") }
        GButton { flat: false; height: 22; text: "Passphrase"; onClicked: gs.applyPreset("phrase") }
        GButton { flat: false; height: 22; text: "Readable"; tip: "Apple-style syllable groups"; onClicked: gs.applyPreset("apple") }
        GButton { flat: false; height: 22; text: "6-PIN"; onClicked: gs.applyPreset("pin") }
        GButton { flat: false; height: 22; text: "256-bit Hex"; onClicked: gs.applyPreset("hex256") }
    }

    Segmented {
        model: [
            { text: "Random", tip: "Custom character sets" },
            { text: "Passphrase", tip: "Diceware memorable words" },
            { text: "Readable", tip: "Pronounceable syllable groups" },
            { text: "PIN / Hex", tip: "Numeric PIN or cryptographic hex token" },
            { text: "Pattern", tip: "Custom template (e.g. W-W-dddd-s)" }
        ]
        current: gs.mode
        onPicked: i => { gs.mode = i; gs.regenerate() }
    }

    // Output display box
    Rectangle {
        width: parent.width
        height: Math.max(44, outLbl.implicitHeight + 22)
        radius: Theme.glassRadius - 2
        color: Theme.field
        border.width: 1; border.color: Theme.separator
        GLabel {
            id: outLbl
            anchors.left: parent.left; anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            anchors.leftMargin: 12; anchors.rightMargin: 44
            font.family: Theme.mono
            font.pixelSize: Theme.title
            wrapMode: Text.WrapAnywhere
            elide: Text.ElideNone
            text: gs.generated
        }
        GButton {
            anchors.right: parent.right; anchors.rightMargin: 6
            anchors.verticalCenter: parent.verticalCenter
            iconName: "view-refresh"
            tip: "Generate another"
            onClicked: gs.regenerate()
        }
    }

    // Entropy meter
    Row {
        width: parent.width
        spacing: 10
        Rectangle {
            width: 140; height: 6; radius: 3
            anchors.verticalCenter: parent.verticalCenter
            color: Theme.separator
            Rectangle {
                readonly property int sc: (gs.strength || {}).score || 0
                width: parent.width * Math.min(1, (sc + 1) / 5.0)
                height: parent.height; radius: 3
                color: sc >= 3 ? Theme.good : sc === 2 ? "#ffd60a" : Theme.danger
            }
        }
        GLabel {
            font.pixelSize: Theme.small
            color: Theme.fgSecondary
            text: ((gs.strength || {}).label || "") + " · " + Math.round((gs.strength || {}).entropy_bits || 0) + " bits of entropy"
        }
    }

    // 0: Random controls
    Column {
        visible: gs.mode === 0
        width: parent.width
        spacing: 8
        Row {
            width: parent.width; spacing: 10
            GLabel { text: "Length: " + gs.pwLength; width: 90; anchors.verticalCenter: parent.verticalCenter }
            Slider {
                width: parent.width - 100
                from: 6; to: 128; stepSize: 1
                value: gs.pwLength
                onMoved: { gs.pwLength = Math.round(value); gs.regenerate() }
            }
        }
        Grid {
            columns: 2; columnSpacing: 20; rowSpacing: 8
            Row { spacing: 8; GSwitch { checked: gs.useLower; onToggled: { gs.useLower = checked; gs.regenerate() } } GLabel { text: "a–z Lowercase"; anchors.verticalCenter: parent.verticalCenter } }
            Row { spacing: 8; GSwitch { checked: gs.useUpper; onToggled: { gs.useUpper = checked; gs.regenerate() } } GLabel { text: "A–Z Uppercase"; anchors.verticalCenter: parent.verticalCenter } }
            Row { spacing: 8; GSwitch { checked: gs.useDigits; onToggled: { gs.useDigits = checked; gs.regenerate() } } GLabel { text: "0–9 Digits"; anchors.verticalCenter: parent.verticalCenter } }
            Row { spacing: 8; GSwitch { checked: gs.useSymbols; onToggled: { gs.useSymbols = checked; gs.regenerate() } } GLabel { text: "!@# Symbols"; anchors.verticalCenter: parent.verticalCenter } }
            Row { spacing: 8; GSwitch { checked: gs.excludeLookalikes; onToggled: { gs.excludeLookalikes = checked; gs.regenerate() } } GLabel { text: "Avoid lookalikes (0O1lI)"; anchors.verticalCenter: parent.verticalCenter } }
        }
        Row {
            width: parent.width; spacing: 8
            GField {
                width: (parent.width - 8) / 2
                font.family: Theme.mono
                text: gs.customSymbols
                placeholderText: "Custom symbols (blank = all)"
                onTextChanged: { gs.customSymbols = text; gs.regenerate() }
            }
            GField {
                width: (parent.width - 8) / 2
                font.family: Theme.mono
                text: gs.excludeChars
                placeholderText: "Exclude chars (e.g. \"'\\)"
                onTextChanged: { gs.excludeChars = text; gs.regenerate() }
            }
        }
    }

    // 1: Passphrase controls
    Column {
        visible: gs.mode === 1
        width: parent.width
        spacing: 8
        Row {
            width: parent.width; spacing: 10
            GLabel { text: "Words: " + gs.ppWords; width: 90; anchors.verticalCenter: parent.verticalCenter }
            Slider {
                width: parent.width - 100
                from: 3; to: 14; stepSize: 1
                value: gs.ppWords
                onMoved: { gs.ppWords = Math.round(value); gs.regenerate() }
            }
        }
        Row {
            width: parent.width; spacing: 10
            GLabel { text: "Separator:"; anchors.verticalCenter: parent.verticalCenter }
            GField { width: 64; font.family: Theme.mono; text: gs.ppSep; onTextChanged: { gs.ppSep = text; gs.regenerate() } }
            GLabel { text: "Case:"; anchors.verticalCenter: parent.verticalCenter }
            GButton { flat: false; height: 24; text: "Title"; checked: gs.ppCase === "title"; onClicked: { gs.ppCase = "title"; gs.regenerate() } }
            GButton { flat: false; height: 24; text: "lower"; checked: gs.ppCase === "lower"; onClicked: { gs.ppCase = "lower"; gs.regenerate() } }
            GButton { flat: false; height: 24; text: "UPPER"; checked: gs.ppCase === "upper"; onClicked: { gs.ppCase = "upper"; gs.regenerate() } }
        }
        Row {
            spacing: 16
            Row { spacing: 8; GSwitch { checked: gs.ppNum; onToggled: { gs.ppNum = checked; gs.regenerate() } } GLabel { text: "Include Number"; anchors.verticalCenter: parent.verticalCenter } }
            Row { spacing: 8; GSwitch { checked: gs.ppSym; onToggled: { gs.ppSym = checked; gs.regenerate() } } GLabel { text: "Include Symbol"; anchors.verticalCenter: parent.verticalCenter } }
        }
    }

    // 2: Pronounceable controls
    Column {
        visible: gs.mode === 2
        width: parent.width
        spacing: 8
        Row {
            width: parent.width; spacing: 10
            GLabel { text: "Groups: " + gs.prGroups; width: 100; anchors.verticalCenter: parent.verticalCenter }
            Slider { width: parent.width - 110; from: 2; to: 6; stepSize: 1; value: gs.prGroups; onMoved: { gs.prGroups = Math.round(value); gs.regenerate() } }
        }
        Row {
            width: parent.width; spacing: 10
            GLabel { text: "Per Group: " + gs.prGroupLen; width: 100; anchors.verticalCenter: parent.verticalCenter }
            Slider { width: parent.width - 110; from: 4; to: 8; stepSize: 1; value: gs.prGroupLen; onMoved: { gs.prGroupLen = Math.round(value); gs.regenerate() } }
        }
        Row {
            spacing: 16
            Row { spacing: 8; GSwitch { checked: gs.prCap; onToggled: { gs.prCap = checked; gs.regenerate() } } GLabel { text: "Capitalize a group"; anchors.verticalCenter: parent.verticalCenter } }
            Row { spacing: 8; GSwitch { checked: gs.prDigit; onToggled: { gs.prDigit = checked; gs.regenerate() } } GLabel { text: "Embed a digit"; anchors.verticalCenter: parent.verticalCenter } }
        }
    }

    // 3: PIN / Hex controls
    Column {
        visible: gs.mode === 3
        width: parent.width
        spacing: 8
        Row {
            spacing: 8
            GButton { flat: false; text: "Numeric PIN"; checked: !gs.isHex; onClicked: { gs.isHex = false; gs.pinHexLen = 6; gs.regenerate() } }
            GButton { flat: false; text: "Hex Key / Token"; checked: gs.isHex; onClicked: { gs.isHex = true; gs.pinHexLen = 64; gs.regenerate() } }
        }
        Row {
            width: parent.width; spacing: 10
            GLabel { text: (gs.isHex ? "Hex chars: " : "Digits: ") + gs.pinHexLen; width: 110; anchors.verticalCenter: parent.verticalCenter }
            Slider {
                width: parent.width - 120
                from: gs.isHex ? 16 : 4
                to: gs.isHex ? 128 : 16
                stepSize: gs.isHex ? 8 : 1
                value: gs.pinHexLen
                onMoved: { gs.pinHexLen = Math.round(value); gs.regenerate() }
            }
        }
    }

    // 4: Custom Pattern controls
    Column {
        visible: gs.mode === 4
        width: parent.width
        spacing: 6
        GLabel { text: "Pattern Template"; font.pixelSize: Theme.small; color: Theme.fgSecondary }
        GField {
            width: parent.width
            font.family: Theme.mono
            text: gs.patternText
            placeholderText: "e.g. W-W-dddd-s or Aaaa-dddd-ssss"
            onTextChanged: { gs.patternText = text; gs.regenerate() }
        }
        GLabel {
            width: parent.width
            font.pixelSize: Theme.caption
            color: Theme.fgTertiary
            wrapMode: Text.Wrap; elide: Text.ElideNone
            text: "a=lower  A=upper  l=letter  d=digit  s=safe symbol  S=symbol  h/H=hex  c=consonant  v=vowel  w=word  W=Word  *=any  \\x=literal"
        }
    }

    buttons: [
        PushButton { text: "Close"; onClicked: gs.close() },
        PushButton {
            text: "Copy"
            primary: !gs.applyCallback
            onClicked: {
                win.lt.copySecret(gs.generated, true)
                win.toast.show("Generated password copied.")
                gs.close()
            }
        },
        PushButton {
            visible: !!gs.applyCallback
            text: "Use Password"
            primary: true
            onClicked: {
                if (gs.applyCallback) gs.applyCallback(gs.generated)
                gs.close()
            }
        }
    ]
}
