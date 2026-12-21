import QtQuick

Item {
    id: root
    property string title: ""
    property string body: ""
    EmptyStatePanel { title: root.title; detail: root.body }
}
