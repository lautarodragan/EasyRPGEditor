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

    /** lcf::rpg::Item::Type */
    property int itemType: 0

    readonly property bool isWeapon: itemType === 1
    readonly property bool isEquipment: itemType >= 1 && itemType <= 5
    readonly property bool isArmor: itemType >= 2 && itemType <= 5

    function refreshType() {
        itemType = jsonData ? jsonData.num("type") : 0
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
        Models.ListElement { value: 0; text: qsTr("Common Item") }
        Models.ListElement { value: 1; text: qsTr("Weapon") }
        Models.ListElement { value: 2; text: qsTr("Shield") }
        Models.ListElement { value: 3; text: qsTr("Armor") }
        Models.ListElement { value: 4; text: qsTr("Helmet") }
        Models.ListElement { value: 5; text: qsTr("Accessory") }
        Models.ListElement { value: 6; text: qsTr("Medicine") }
        Models.ListElement { value: 7; text: qsTr("Skill Book") }
        Models.ListElement { value: 8; text: qsTr("Seed") }
        Models.ListElement { value: 9; text: qsTr("Special") }
        Models.ListElement { value: 10; text: qsTr("Switch") }
    }

    Models.ListModel {
        id: targetModel
        Models.ListElement { value: 0; text: qsTr("One Ally") }
        Models.ListElement { value: 1; text: qsTr("Entire Party") }
    }

    Models.ListModel {
        id: usingMessageModel
        Models.ListElement { value: 0; text: qsTr("Show the item name") }
        Models.ListElement { value: 1; text: qsTr("Show the skill message") }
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

    /** ComboBox listing the entries of a database list, e.g. "skills" */
    component DatabaseComboBox : Ez.ComboBox {
        property string listKey
        jsonData: root.jsonData
        Layout.fillWidth: true
        model: Ez.ProjectData.database().list(listKey)
    }

    Ez.GridLaneLayout {
        id: cardLayout

        model: {
            let cards = [card_general]
            if (root.isEquipment) {
                cards.push(card_equipment)
                cards.push(card_attributes)
                cards.push(card_states)
            } else if (root.itemType === 6) {
                cards.push(card_medicine)
                cards.push(card_states)
            } else if (root.itemType === 7 || root.itemType === 9) {
                cards.push(card_skill)
            } else if (root.itemType === 8) {
                cards.push(card_seed)
            } else if (root.itemType === 10) {
                cards.push(card_switch)
            }
            if (root.itemType >= 1 && root.itemType <= 9) {
                cards.push(card_users)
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
                model: typeModel
                Kirigami.FormData.label: qsTr("Type")
                Layout.fillWidth: true
            }

            NumberField {
                key: "price"
                from: 0
                Kirigami.FormData.label: qsTr("Price")
            }

            NumberField {
                key: "uses"
                from: 0
                visible: root.itemType >= 6
                Kirigami.FormData.label: qsTr("Uses")
                // 0 means unlimited uses
                textFromValue: function(value, locale) {
                    return value === 0 ? qsTr("Unlimited") : Number(value).toLocaleString(locale, 'f', 0)
                }
            }
        }
    }

    Component {
        id: card_equipment
        Ez.Card {
            title: root.isWeapon ? qsTr("Weapon") : qsTr("Armor")

            NumberField {
                key: "atk_points1"
                Kirigami.FormData.label: qsTr("Attack")
            }

            NumberField {
                key: "def_points1"
                Kirigami.FormData.label: qsTr("Defense")
            }

            NumberField {
                key: "spi_points1"
                Kirigami.FormData.label: qsTr("Spirit")
            }

            NumberField {
                key: "agi_points1"
                Kirigami.FormData.label: qsTr("Agility")
            }

            NumberField {
                key: "hit"
                from: 0
                to: 100
                suffix: "%"
                visible: root.isWeapon
                Kirigami.FormData.label: qsTr("Hit Rate")
            }

            NumberField {
                key: "critical_hit"
                from: 0
                to: 100
                suffix: "%"
                visible: root.isWeapon
                Kirigami.FormData.label: qsTr("Critical Rate")
            }

            NumberField {
                key: "sp_cost"
                from: 0
                visible: root.isWeapon
                Kirigami.FormData.label: qsTr("SP Cost")
            }

            DatabaseComboBox {
                key: "animation_id"
                listKey: "animations"
                visible: root.isWeapon
                Kirigami.FormData.label: qsTr("Battle Animation")
            }

            JsonCheckBox {
                key: "two_handed"
                text: qsTr("Two-handed")
                visible: root.isWeapon
                Kirigami.FormData.label: qsTr("Options")
            }

            JsonCheckBox {
                key: "preemptive"
                text: qsTr("Always attack first")
                visible: root.isWeapon
            }

            JsonCheckBox {
                key: "dual_attack"
                text: qsTr("Attack twice")
                visible: root.isWeapon
            }

            JsonCheckBox {
                key: "attack_all"
                text: qsTr("Attack all enemies")
                visible: root.isWeapon
            }

            JsonCheckBox {
                key: "ignore_evasion"
                text: qsTr("Ignore enemy evasion")
                visible: root.isWeapon
            }

            JsonCheckBox {
                key: "prevent_critical"
                text: qsTr("Prevent critical hits")
                visible: root.isArmor
                Kirigami.FormData.label: qsTr("Options")
            }

            JsonCheckBox {
                key: "raise_evasion"
                text: qsTr("Raise evasion")
                visible: root.isArmor
            }

            JsonCheckBox {
                key: "half_sp_cost"
                text: qsTr("Halve SP cost")
                visible: root.isArmor
            }

            JsonCheckBox {
                key: "no_terrain_damage"
                text: qsTr("No terrain damage")
                visible: root.isArmor
            }

            JsonCheckBox {
                key: "cursed"
                text: qsTr("Cursed (cannot be unequipped)")
                visible: root.is2k3
            }

            JsonCheckBox {
                id: useSkillCheck
                key: "use_skill"
                text: qsTr("Can be used as a skill")
                visible: root.is2k3
            }

            DatabaseComboBox {
                key: "skill_id"
                listKey: "skills"
                visible: root.is2k3
                enabled: useSkillCheck.checked
                Kirigami.FormData.label: qsTr("Skill")
            }
        }
    }

    Component {
        id: card_medicine
        Ez.Card {
            title: qsTr("Medicine")

            Ez.ComboBox {
                jsonData: root.jsonData
                key: "entire_party"
                model: targetModel
                Kirigami.FormData.label: qsTr("Target")
                Layout.fillWidth: true
                // entire_party is a bool, the model uses 0 and 1
                function onDataChanged() {
                    if (jsonData !== null) {
                        currentIndex = jsonData.boolean(key) ? 1 : 0
                    }
                }
                onActivated: jsonData.set(key, currentValue === 1)
            }

            RowLayout {
                Kirigami.FormData.label: qsTr("Recover HP")
                NumberField { key: "recover_hp_rate"; from: 0; to: 100; suffix: "%" }
                Controls.Label { text: "+" }
                NumberField { key: "recover_hp"; from: 0 }
            }

            RowLayout {
                Kirigami.FormData.label: qsTr("Recover SP")
                NumberField { key: "recover_sp_rate"; from: 0; to: 100; suffix: "%" }
                Controls.Label { text: "+" }
                NumberField { key: "recover_sp"; from: 0 }
            }

            JsonCheckBox {
                key: "occasion_field1"
                text: qsTr("Only usable on the map")
                Kirigami.FormData.label: qsTr("Options")
            }

            JsonCheckBox {
                key: "ko_only"
                text: qsTr("Only on knocked out allies")
            }
        }
    }

    Component {
        id: card_skill
        Ez.Card {
            title: root.itemType === 7 ? qsTr("Skill Book") : qsTr("Special")

            DatabaseComboBox {
                key: "skill_id"
                listKey: "skills"
                Kirigami.FormData.label: root.itemType === 7 ? qsTr("Learns") : qsTr("Invokes")
            }

            Ez.ComboBox {
                jsonData: root.jsonData
                key: "using_message"
                model: usingMessageModel
                visible: root.itemType === 9
                Kirigami.FormData.label: qsTr("Message")
                Layout.fillWidth: true
            }
        }
    }

    Component {
        id: card_seed
        Ez.Card {
            title: qsTr("Seed")

            NumberField { key: "max_hp_points"; Kirigami.FormData.label: qsTr("Max HP") }
            NumberField { key: "max_sp_points"; Kirigami.FormData.label: qsTr("Max SP") }
            NumberField { key: "atk_points2"; Kirigami.FormData.label: qsTr("Attack") }
            NumberField { key: "def_points2"; Kirigami.FormData.label: qsTr("Defense") }
            NumberField { key: "spi_points2"; Kirigami.FormData.label: qsTr("Spirit") }
            NumberField { key: "agi_points2"; Kirigami.FormData.label: qsTr("Agility") }
        }
    }

    Component {
        id: card_switch
        Ez.Card {
            title: qsTr("Switch")

            DatabaseComboBox {
                key: "switch_id"
                listKey: "switches"
                Kirigami.FormData.label: qsTr("Turns ON")
            }

            JsonCheckBox {
                key: "occasion_field2"
                text: qsTr("On the map")
                Kirigami.FormData.label: qsTr("Usable")
            }

            JsonCheckBox {
                key: "occasion_battle"
                text: qsTr("In battle")
            }
        }
    }

    Component {
        id: card_attributes
        Ez.Card {
            title: root.isWeapon ? qsTr("Attack Attributes") : qsTr("Resisted Attributes")

            Ez.BitSetList {
                jsonData: root.jsonData
                key: "attribute_set"
                listKey: "attributes"
            }
        }
    }

    Component {
        id: card_states
        Ez.Card {
            title: root.itemType === 6 ? qsTr("Cured States")
                 : root.isWeapon ? qsTr("Inflicted States") : qsTr("Resisted States")

            NumberField {
                key: "state_chance"
                from: 0
                to: 100
                suffix: "%"
                visible: root.isEquipment
                Kirigami.FormData.label: qsTr("Chance")
            }

            Ez.BitSetList {
                jsonData: root.jsonData
                key: "state_set"
                listKey: "states"
            }
        }
    }

    Component {
        id: card_users
        Ez.Card {
            title: root.isEquipment ? qsTr("Equippable By") : qsTr("Usable By")

            Ez.BitSetList {
                jsonData: root.jsonData
                key: "actor_set"
                listKey: "actors"
                Kirigami.FormData.label: qsTr("Actors")
            }

            Ez.BitSetList {
                visible: root.is2k3
                jsonData: root.jsonData
                key: "class_set"
                listKey: "classes"
                Kirigami.FormData.label: qsTr("Classes")
            }
        }
    }
}
