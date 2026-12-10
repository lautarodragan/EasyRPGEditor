// SPDX-FileCopyrightText: EasyRPG Editor Authors
// SPDX-License-Identifier: GPL-3.0-or-later

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as Controls
import QtQml.Models as Models
import org.kde.kirigami as Kirigami
import org.easyrpg.editor as Ez

DatabaseEntryPage {
    id: root

    Models.ListModel {
        id: animTypeModel
        Models.ListElement { value: 0; text: qsTr("1-2-3-2") }
        Models.ListElement { value: 1; text: qsTr("1-2-3") }
    }

    Models.ListModel {
        id: animSpeedModel
        Models.ListElement { value: 0; text: qsTr("Slow") }
        Models.ListElement { value: 1; text: qsTr("Fast") }
    }

    Ez.FormLayout {
        anchors.fill: parent

        Ez.TextField {
            jsonData: root.jsonData
            key: "name"
            Kirigami.FormData.label: qsTr("Name")
        }

        Ez.ImageViewer {
            id: imageViewer
            Kirigami.FormData.label: qsTr("Graphic")
            directory: "ChipSet"
            filename: root.jsonData.str("chipset_name")

            pickerData: Ez.PickerData {
                Component.onCompleted: filename = imageViewer.filename
            }
            onAccepted: {
                imageViewer.filename = pickerData.filename
                root.jsonData.set("chipset_name", pickerData.filename)
            }
        }

        Ez.ComboBox {
            jsonData: root.jsonData
            key: "animation_type"
            Kirigami.FormData.label: qsTr("Water animation")
            model: animTypeModel
        }

        Ez.ComboBox {
            jsonData: root.jsonData
            key: "animation_speed"
            Kirigami.FormData.label: qsTr("Animation speed")
            model: animSpeedModel
        }

        Kirigami.Separator {
            Kirigami.FormData.isSection: true
            Kirigami.FormData.label: qsTr("Tiles")
        }

        RowLayout {
            id: layerBar
            property int currentIndex: 0
            Kirigami.FormData.label: qsTr("Layer")
            Repeater {
                model: [qsTr("Lower"), qsTr("Upper")]
                Controls.RadioButton {
                    required property int index
                    required property string modelData
                    text: modelData
                    checked: layerBar.currentIndex === index
                    onToggled: layerBar.currentIndex = index
                }
            }
            onCurrentIndexChanged: {
                // Terrain is only for the lower layer, Counter only for the upper
                if (currentIndex === 0 && modeBar.currentIndex === 3) modeBar.currentIndex = 0
                if (currentIndex === 1 && modeBar.currentIndex === 2) modeBar.currentIndex = 0
            }
        }

        RowLayout {
            id: modeBar
            property int currentIndex: 0
            Kirigami.FormData.label: qsTr("Edit")
            Repeater {
                model: [qsTr("Passability"), qsTr("Directions"), qsTr("Terrain"), qsTr("Counter")]
                Controls.RadioButton {
                    required property int index
                    required property string modelData
                    text: modelData
                    checked: modeBar.currentIndex === index
                    onToggled: modeBar.currentIndex = index
                    visible: (index !== 2 || layerBar.currentIndex === 0) && (index !== 3 || layerBar.currentIndex === 1)
                }
            }
        }

        Controls.ComboBox {
            id: terrainCombo
            visible: modeBar.currentIndex === 2
            Kirigami.FormData.label: qsTr("Terrain")
            model: Ez.ProjectData.database().list("terrains")
            textRole: "text"
            valueRole: "value"
            onActivated: chipsetView.terrainId = currentValue
            Component.onCompleted: currentIndex = indexOfValue(chipsetView.terrainId)
            Connections {
                target: chipsetView
                function onTerrainIdChanged() {
                    terrainCombo.currentIndex = terrainCombo.indexOfValue(chipsetView.terrainId)
                }
            }
        }

        Controls.Label {
            Layout.maximumWidth: chipsetView.implicitWidth * 1.5
            wrapMode: Text.WordWrap
            opacity: 0.7
            text: {
                switch (modeBar.currentIndex) {
                case 0: return layerBar.currentIndex === 0
                    ? qsTr("Click a tile to toggle between passable (O) and blocked (X).")
                    : qsTr("Click a tile to cycle between passable (O), blocked (X) and above the hero (☆).")
                case 1: return qsTr("Click near an edge to toggle passing in that direction. Click the center to toggle all.")
                case 2: return qsTr("Click a tile to assign the selected terrain. Right click picks the terrain of a tile.")
                case 3: return qsTr("Click a tile to toggle the counter flag (talk to events across it).")
                }
                return ""
            }
        }

        Ez.ChipsetPaintedItem {
            id: chipsetView
            tileSize: 40
            projectData: Ez.ProjectData
            jsonData: root.jsonData
            filename: imageViewer.filename
            tileLayer: layerBar.currentIndex
            mode: modeBar.currentIndex
        }
    }
}
