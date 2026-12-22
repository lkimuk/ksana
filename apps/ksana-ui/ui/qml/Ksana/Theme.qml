pragma Singleton
import QtQuick
import QtCore

QtObject {
    id: palette
    property alias mode: settings.mode
    readonly property Settings preferences: Settings {
        id: settings
        category: "appearance"
        property string mode: "dark"
    }
    readonly property bool dark: mode === "system" ? Application.styleHints.colorScheme === Qt.Dark : mode === "dark"
    readonly property color page: dark ? "#161616" : "#f6f7fa"
    readonly property color chrome: dark ? "#1c1c1c" : "#fafbfc"
    readonly property color sidebar: dark ? "#202020" : "#f0f2f6"
    readonly property color panel: dark ? "#1f1f1f" : "#ffffff"
    readonly property color field: dark ? "#181818" : "#f7f8fa"
    readonly property color hover: dark ? "#292929" : "#e8edf4"
    readonly property color pressed: dark ? "#3c3c3c" : "#dbe3ee"
    readonly property color selected: dark ? "#353535" : "#dceafa"
    readonly property color outgoingBubble: dark ? "#2b3946" : selected
    readonly property color line: dark ? "#333333" : "#dfe3e9"
    readonly property color edge: dark ? "#484848" : "#ccd3de"
    readonly property color ink: dark ? "#ededed" : "#202733"
    readonly property color secondary: dark ? "#b8b8b8" : "#515f70"
    readonly property color muted: dark ? "#969696" : "#627186"
    readonly property color accent: dark ? "#7fc3ff" : "#1961a4"
    readonly property color mark: dark ? "#609de6" : "#316fbc"
    readonly property color button: dark ? "#2675b9" : "#2369ac"
    readonly property color success: dark ? "#82d3b0" : "#18734d"
    readonly property color warning: dark ? "#edbd78" : "#965906"
    readonly property color failure: dark ? "#fa9494" : "#ad303b"
    readonly property color chartMe: dark ? "#529fe5" : "#1961a4"
    readonly property color chartPeer: dark ? "#d18637" : "#a65806"
    readonly property color heatmap0: dark ? "#262c33" : "#ebedf0"
    readonly property color heatmap1: dark ? "#0e4429" : "#9be9a8"
    readonly property color heatmap2: dark ? "#006d32" : "#40c463"
    readonly property color heatmap3: dark ? "#26a641" : "#30a14e"
    readonly property color heatmap4: dark ? "#39d353" : "#216e39"
    readonly property string family: Qt.platform.os === "windows" ? "Microsoft YaHei UI" : Application.font.family
    readonly property string mono: Qt.platform.os === "windows" ? "Consolas" : "monospace"
    readonly property int margin: 18
    readonly property int radius: 7
    function toggle() { mode = dark ? "light" : "dark" }
}
