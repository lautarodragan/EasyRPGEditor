// SPDX-FileCopyrightText: EasyRPG Editor Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as Controls
import org.kde.kirigami as Kirigami
import org.easyrpg.editor as Ez

/**
 * A scrollable list of checkboxes, one per entry of a database list
 * (e.g. "actors"), bound to a bit array (e.g. "actor_set").
 */
Controls.Frame {
    id: root

    /** Bit array to edit */
    property string key
    property Ez.JsonView jsonData

    /** Database list providing the entries, e.g. "actors" */
    property string listKey

    /** Maximum visible rows before scrolling */
    property int visibleRows: 8

    Layout.fillWidth: true
    padding: Kirigami.Units.smallSpacing

    implicitHeight: Math.min(column.implicitHeight, visibleRows * Kirigami.Units.gridUnit * 1.6) + topPadding + bottomPadding

    Controls.ScrollView {
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth

        Column {
            id: column
            width: parent.width

            Repeater {
                model: root.listKey !== "" ? Ez.ProjectData.database().list(root.listKey) : null

                Controls.CheckBox {
                    id: cb
                    required property int index
                    required property var model

                    width: column.width
                    text: model.text
                    checked: root.jsonData ? root.jsonData.bit(root.key, index) : false

                    onToggled: {
                        root.jsonData.setBit(root.key, index, checked)
                        checked = Qt.binding(() => root.jsonData ? root.jsonData.bit(root.key, index) : false)
                    }
                }
            }
        }
    }
}
