import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Rectangle {
    id: root

    required property string activeView
    required property var accounts
    required property string selectedAccount
    required property bool accountBusy
    property bool collapsed: false
    readonly property int expandedWidth: 248
    readonly property int collapsedWidth: 56
    signal viewRequested(string view)
    signal accountRequested(string accountId)

    color: "#444341"

    Rectangle {
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.topMargin: 40
        width: 1
        color: "#444341"
        z: 2
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 40

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: root.collapsed ? 0 : 22
                anchors.rightMargin: root.collapsed ? 0 : 20
                spacing: 10

                Item {
                    Layout.preferredWidth: root.collapsed ? root.collapsedWidth : 24
                    Layout.fillHeight: true
                    Layout.alignment: Qt.AlignVCenter

                    Image {
                        visible: !root.collapsed
                        anchors.centerIn: parent
                        source: "qrc:/icons/nav-brand.svg"
                        sourceSize.width: 16
                        sourceSize.height: 16
                        width: 16
                        height: 16
                    }

                    SidebarToggleButton {
                        visible: root.collapsed
                        framed: false
                        anchors.centerIn: parent
                        onClicked: root.collapsed = false
                    }
                }

                Text {
                    visible: !root.collapsed
                    text: "Ksana"
                    color: "#f3f0e8"
                    font.pixelSize: 14
                    font.weight: Font.Bold
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                }

                SidebarToggleButton {
                    visible: !root.collapsed
                    Layout.preferredWidth: 24
                    Layout.preferredHeight: 24
                    framed: false
                    onClicked: root.collapsed = true
                }
            }
        }

        ComboBox {
            id: picker
            objectName: "accountPicker"
            Layout.fillWidth: true
            Layout.preferredWidth: 0
            Layout.minimumWidth: 0
            Layout.preferredHeight: 54
            model: root.accounts
            currentIndex: root.accounts ? root.accounts.indexOf(root.selectedAccount) : -1
            enabled: count > 1 && !root.accountBusy
            hoverEnabled: true
            focusPolicy: Qt.StrongFocus
            Accessible.name: "微信账号：" + root.selectedAccount
            ToolTip.text: root.selectedAccount
            ToolTip.visible: hovered && !popup.visible && !!root.selectedAccount
            ToolTip.delay: 500
            onActivated: function(index) { root.accountRequested(textAt(index)) }
            visible: !root.collapsed
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 0

            SidebarItem {
                text: "Overview"
                iconSource: "qrc:/icons/nav-shield.svg"
                collapsed: root.collapsed
                active: root.activeView === "overview"
                onClicked: root.viewRequested("overview")
            }

            SidebarItem {
                text: "密钥解密"
                iconSource: "qrc:/icons/nav-activity.svg"
                collapsed: root.collapsed
                active: root.activeView === "decrypt"
                onClicked: root.viewRequested("decrypt")
            }

            SidebarItem {
                text: "消息"
                iconSource: "qrc:/icons/nav-message.svg"
                collapsed: root.collapsed
                onClicked: root.viewRequested("messages")
                active: root.activeView === "messages"
            }

            SidebarItem {
                text: "朋友圈"
                iconSource: "qrc:/icons/nav-moments.svg"
                collapsed: root.collapsed
                active: root.activeView === "moments"
                onClicked: root.viewRequested("moments")
            }

        }

        Item {
            Layout.fillHeight: true
        }

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 56

            Rectangle {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.top: parent.top
                height: 1
                color: "#565451"
            }

            SidebarItem {
                anchors.fill: parent
                text: "设置"
                iconSource: "qrc:/icons/nav-settings.svg"
                collapsed: root.collapsed
                active: root.activeView === "settings"
                showChevron: !root.collapsed
                onClicked: root.viewRequested("settings")
            }
        }
    }

    component SidebarToggleButton: Rectangle {
        id: toggleButton

        property bool framed: true
        signal clicked()

        implicitWidth: 24
        implicitHeight: 24
        radius: 5
        color: toggleMouse.containsMouse ? "#53514e" : "transparent"
        border.width: framed ? 1 : 0
        border.color: "#686561"

        SidebarToggleGlyph {
            anchors.centerIn: parent
            strokeColor: "#d8d3ca"
        }

        MouseArea {
            id: toggleMouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: toggleButton.clicked()
        }
    }

    component SidebarToggleGlyph: Canvas {
        id: glyph

        property color strokeColor: "#6b778c"

        width: 16
        height: 16
        onPaint: {
            const ctx = getContext("2d")
            ctx.clearRect(0, 0, width, height)
            ctx.strokeStyle = strokeColor
            ctx.lineWidth = 1.6
            ctx.lineCap = "round"
            ctx.lineJoin = "round"

            const x = 3.2
            const y = 2.6
            const w = 9.8
            const h = 10.8
            const r = 2.0

            ctx.beginPath()
            ctx.moveTo(x + r, y)
            ctx.lineTo(x + w - r, y)
            ctx.quadraticCurveTo(x + w, y, x + w, y + r)
            ctx.lineTo(x + w, y + h - r)
            ctx.quadraticCurveTo(x + w, y + h, x + w - r, y + h)
            ctx.lineTo(x + r, y + h)
            ctx.quadraticCurveTo(x, y + h, x, y + h - r)
            ctx.lineTo(x, y + r)
            ctx.quadraticCurveTo(x, y, x + r, y)
            ctx.stroke()

            ctx.beginPath()
            ctx.moveTo(x + 3.5, y + 0.8)
            ctx.lineTo(x + 3.5, y + h - 0.8)
            ctx.stroke()
        }

        onStrokeColorChanged: requestPaint()
    }
}
