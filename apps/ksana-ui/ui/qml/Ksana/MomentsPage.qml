import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

Item {
    id: root

    property var momentController
    property var decryptionController

    function useDecryptedArtifacts() {
        if (!root.momentController || !root.decryptionController) {
            return
        }
        const snsPath = root.decryptionController.artifactPathForRole("moments")
        if (snsPath.length > 0) {
            root.momentController.snsDbPath = snsPath
        }
    }

    Rectangle { anchors.fill: parent; color: "#141416" }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 24
        spacing: 16

        RowLayout {
            Layout.fillWidth: true
            ColumnLayout {
                Layout.fillWidth: true
                Text { text: "Moments"; color: "#f3f0e8"; font.pixelSize: 24; font.weight: Font.DemiBold }
                Text { text: "Read decrypted sns sqlite and download timeline media"; color: "#aaa6b4"; font.pixelSize: 12 }
            }
            PrimaryButton {
                text: "Use artifacts"
                iconSource: "qrc:/icons/archive.svg"
                secondary: true
                enabled: root.momentController !== null && root.momentController !== undefined
                         && root.decryptionController !== null && root.decryptionController !== undefined
                         && root.decryptionController.hasDecryptedSqlites
                onClicked: root.useDecryptedArtifacts()
            }
            PrimaryButton {
                text: root.momentController && root.momentController.busy ? "Working" : "Load"
                iconSource: "qrc:/icons/moments.svg"
                enabled: root.momentController !== null && root.momentController !== undefined && !root.momentController.busy
                onClicked: root.momentController.loadMoments()
            }
            PrimaryButton {
                text: "Download media"
                iconSource: "qrc:/icons/folder-open.svg"
                secondary: true
                enabled: root.momentController !== null && root.momentController !== undefined
                         && !root.momentController.busy && root.momentController.postCount > 0
                onClicked: root.momentController.downloadMedia()
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 12
            WorkflowField { label: "sns.db.sqlite"; value: root.momentController ? root.momentController.snsDbPath : ""; pickerMode: "file"; onValueEdited: root.momentController.snsDbPath = value }
            WorkflowField { label: "media output directory"; value: root.momentController ? root.momentController.mediaOutputDir : ""; pickerMode: "folder"; onValueEdited: root.momentController.mediaOutputDir = value }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 14
            CheckBox { text: "thumbs"; checked: root.momentController ? root.momentController.includeThumbnails : true; onToggled: root.momentController.includeThumbnails = checked }
            CheckBox { text: "live videos"; checked: root.momentController ? root.momentController.includeLiveVideos : true; onToggled: root.momentController.includeLiveVideos = checked }
            CheckBox { text: "HTTP fallback"; checked: root.momentController ? root.momentController.allowHttpFallback : true; onToggled: root.momentController.allowHttpFallback = checked }
            Text { text: "limit"; color: "#aaa6b4"; font.pixelSize: 12 }
            SpinBox { from: 1; to: 1000; value: root.momentController ? root.momentController.limit : 50; onValueModified: root.momentController.limit = value }
            Item { Layout.fillWidth: true }
            Text { text: root.momentController ? root.momentController.status : ""; color: "#aaa6b4"; font.pixelSize: 12 }
        }

        RowLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 18

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 8
                color: "#202024"
                border.color: "#3b3a42"
                ListView {
                    id: momentList
                    anchors.fill: parent
                    anchors.margins: 12
                    clip: true
                    spacing: 6
                    model: root.momentController ? root.momentController.momentModel : null
                    delegate: Rectangle {
                        width: momentList.width
                        height: 72
                        radius: 7
                        color: "#222127"
                        border.color: "#34323b"
                        ColumnLayout {
                            anchors.fill: parent
                            anchors.margins: 10
                            spacing: 4
                            RowLayout {
                                Layout.fillWidth: true
                                Text { text: model.nickname.length > 0 ? model.nickname : model.username; color: "#f3f0e8"; font.pixelSize: 12; font.weight: Font.DemiBold; Layout.fillWidth: true; elide: Text.ElideRight }
                                Text { text: model.createTime; color: "#8c8794"; font.pixelSize: 11 }
                            }
                            Text { text: model.content; color: "#cfcad8"; font.pixelSize: 12; elide: Text.ElideRight; Layout.fillWidth: true }
                            Text { text: "media " + model.mediaCount + " · likes " + model.likeCount + " · comments " + model.commentCount; color: "#96919f"; font.pixelSize: 11 }
                        }
                    }
                }
            }

            Rectangle {
                Layout.preferredWidth: 360
                Layout.fillHeight: true
                radius: 8
                color: "#202024"
                border.color: "#3b3a42"
                ArtifactListView {
                    anchors.fill: parent
                    anchors.margins: 12
                    model: root.momentController ? root.momentController.mediaModel : null
                    emptyText: "No media downloads yet"
                }
            }
        }
    }
}
