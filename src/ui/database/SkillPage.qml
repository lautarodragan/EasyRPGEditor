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

    readonly property bool is2k3: Ez.ProjectData.database().num("system/ldb_id") === 2003

    /** lcf::rpg::Skill::Type */
    property int skillType: 0

    /** Normal and subskills share the battle settings */
    readonly property bool isNormal: skillType === 0 || skillType === 4

    function refreshType() {
        skillType = jsonData ? jsonData.num("type") : 0
    }

    onJsonDataChanged: refreshType()
    Component.onCompleted: refreshType()

    Connections {
        target: root.jsonData
        function onValueChanged(jsonPtr) {
            if (jsonPtr === "/type") {
                root.refreshType()
            }
        }
    }

    Models.ListModel {
        id: typeModel
        Models.ListElement { value: 0; text: qsTr("Normal") }
        Models.ListElement { value: 1; text: qsTr("Teleport") }
        Models.ListElement { value: 2; text: qsTr("Escape") }
        Models.ListElement { value: 3; text: qsTr("Switch") }
    }

    Models.ListModel {
        id: typeModel2k3
        Models.ListElement { value: 0; text: qsTr("Normal") }
        Models.ListElement { value: 1; text: qsTr("Teleport") }
        Models.ListElement { value: 2; text: qsTr("Escape") }
        Models.ListElement { value: 3; text: qsTr("Switch") }
        Models.ListElement { value: 4; text: qsTr("Subskill") }
    }

    Models.ListModel {
        id: spTypeModel
        Models.ListElement { value: 0; text: qsTr("Fixed") }
        Models.ListElement { value: 1; text: qsTr("Percentage of Max SP") }
    }

    Models.ListModel {
        id: scopeModel
        Models.ListElement { value: 0; text: qsTr("One Enemy") }
        Models.ListElement { value: 1; text: qsTr("All Enemies") }
        Models.ListElement { value: 2; text: qsTr("User") }
        Models.ListElement { value: 3; text: qsTr("One Ally") }
        Models.ListElement { value: 4; text: qsTr("Entire Party") }
    }

    /** The failure messages are defined in the vocabulary */
    ListModel {
        id: failureModel
        Component.onCompleted: {
            const terms = Ez.ProjectData.database().subtree("terms")
            const keys = ["skill_failure_a", "skill_failure_b", "skill_failure_c", "dodge"]
            for (let i = 0; i < keys.length; ++i) {
                append({ value: i, text: String.fromCharCode(65 + i) + ": " + terms.str(keys[i]) })
            }
        }
    }

    /** SpinBox with a wide range, so values are never clamped */
    component NumberField : Ez.SpinBox {
        jsonData: root.jsonData
        from: -99999
        to: 999999
        editable: true
    }

    component JsonCheckBox : Ez.CheckBox {
        jsonData: root.jsonData
    }

    component DatabaseComboBox : Ez.ComboBox {
        property string listKey
        jsonData: root.jsonData
        Layout.fillWidth: true
        model: Ez.ProjectData.database().list(listKey)
    }

    component JsonSoundViewer : Ez.SoundViewer {
        property string key
        readonly property var soundData: root.jsonData.subtree(key)
        pickerData: Ez.PickerData {
            Component.onCompleted: fromSound(soundData)
        }
        onAccepted: pickerData.toSound(soundData)
    }

    Ez.GridLaneLayout {
        id: cardLayout

        model: {
            let cards = [card_general]
            if (root.isNormal) {
                cards.push(card_effect)
                cards.push(card_states)
                cards.push(card_attributes)
            } else {
                cards.push(card_special)
            }
            return cards
        }
    }

    Component {
        id: card_general
        Ez.Card {
            title: qsTr("General")

            Ez.TextField {
                jsonData: root.jsonData
                key: "name"
                Kirigami.FormData.label: qsTr("Name")
                Layout.fillWidth: true
            }

            Ez.TextField {
                jsonData: root.jsonData
                key: "description"
                Kirigami.FormData.label: qsTr("Description")
                Layout.fillWidth: true
            }

            Ez.ComboBox {
                jsonData: root.jsonData
                key: "type"
                model: root.is2k3 ? typeModel2k3 : typeModel
                Kirigami.FormData.label: qsTr("Type")
                Layout.fillWidth: true
            }

            Ez.ComboBox {
                id: spTypeCombo
                jsonData: root.jsonData
                key: "sp_type"
                model: spTypeModel
                visible: root.is2k3
                Kirigami.FormData.label: qsTr("SP Cost Type")
                Layout.fillWidth: true
            }

            NumberField {
                key: "sp_cost"
                from: 0
                visible: !root.is2k3 || spTypeCombo.currentValue !== 1
                Kirigami.FormData.label: qsTr("SP Cost")
            }

            NumberField {
                key: "sp_percent"
                from: 0
                to: 100
                suffix: "%"
                visible: root.is2k3 && spTypeCombo.currentValue === 1
                Kirigami.FormData.label: qsTr("SP Cost")
            }

            Ez.TextField {
                jsonData: root.jsonData
                key: "using_message1"
                visible: !root.is2k3
                Kirigami.FormData.label: qsTr("Message 1")
                Layout.fillWidth: true
            }

            Ez.TextField {
                jsonData: root.jsonData
                key: "using_message2"
                visible: !root.is2k3
                Kirigami.FormData.label: qsTr("Message 2")
                Layout.fillWidth: true
            }

            Ez.ComboBox {
                jsonData: root.jsonData
                key: "failure_message"
                model: failureModel
                visible: !root.is2k3
                Kirigami.FormData.label: qsTr("Failure Message")
                Layout.fillWidth: true
            }
        }
    }

    Component {
        id: card_effect
        Ez.Card {
            title: qsTr("Effect")

            Ez.ComboBox {
                jsonData: root.jsonData
                key: "scope"
                model: scopeModel
                Kirigami.FormData.label: qsTr("Target")
                Layout.fillWidth: true
            }

            DatabaseComboBox {
                key: "animation_id"
                listKey: "animations"
                Kirigami.FormData.label: qsTr("Battle Animation")
            }

            NumberField {
                key: "power"
                from: 0
                Kirigami.FormData.label: qsTr("Base Value")
            }

            NumberField {
                key: "physical_rate"
                from: 0
                to: 10
                Kirigami.FormData.label: qsTr("Attack Influence")
            }

            NumberField {
                key: "magical_rate"
                from: 0
                to: 10
                Kirigami.FormData.label: qsTr("Spirit Influence")
            }

            NumberField {
                key: "variance"
                from: 0
                to: 10
                Kirigami.FormData.label: qsTr("Variance")
            }

            NumberField {
                key: "hit"
                from: 0
                to: 100
                suffix: "%"
                Kirigami.FormData.label: qsTr("Success Rate")
            }

            JsonCheckBox {
                key: "affect_hp"
                text: qsTr("HP")
                Kirigami.FormData.label: qsTr("Affects")
            }
            JsonCheckBox { key: "affect_sp"; text: qsTr("SP") }
            JsonCheckBox { key: "affect_attack"; text: qsTr("Attack") }
            JsonCheckBox { key: "affect_defense"; text: qsTr("Defense") }
            JsonCheckBox { key: "affect_spirit"; text: qsTr("Spirit") }
            JsonCheckBox { key: "affect_agility"; text: qsTr("Agility") }

            JsonCheckBox {
                key: "absorb_damage"
                text: qsTr("Absorb damage")
                Kirigami.FormData.label: qsTr("Options")
            }

            JsonCheckBox {
                key: "ignore_defense"
                text: qsTr("Ignore defense")
            }
        }
    }

    Component {
        id: card_states
        Ez.Card {
            title: qsTr("States")

            JsonCheckBox {
                key: "reverse_state_effect"
                text: qsTr("Inflict on allies / cure on enemies")
                visible: root.is2k3
            }

            Ez.BitSetList {
                jsonData: root.jsonData
                key: "state_effects"
                listKey: "states"
            }
        }
    }

    Component {
        id: card_attributes
        Ez.Card {
            title: qsTr("Attributes")

            JsonCheckBox {
                key: "affect_attr_defence"
                text: qsTr("Change attribute resistance")
            }

            Ez.BitSetList {
                jsonData: root.jsonData
                key: "attribute_effects"
                listKey: "attributes"
            }
        }
    }

    Component {
        id: card_special
        Ez.Card {
            title: root.skillType === 1 ? qsTr("Teleport")
                 : root.skillType === 2 ? qsTr("Escape") : qsTr("Switch")

            JsonSoundViewer {
                key: "sound_effect"
                Kirigami.FormData.label: qsTr("Sound")
            }

            DatabaseComboBox {
                key: "switch_id"
                listKey: "switches"
                visible: root.skillType === 3
                Kirigami.FormData.label: qsTr("Turns ON")
            }

            JsonCheckBox {
                key: "occasion_field"
                text: qsTr("On the map")
                visible: root.skillType === 3
                Kirigami.FormData.label: qsTr("Usable")
            }

            JsonCheckBox {
                key: "occasion_battle"
                text: qsTr("In battle")
                visible: root.skillType === 3
            }
        }
    }
}
