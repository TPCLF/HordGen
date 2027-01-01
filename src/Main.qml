import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Dialogs
import QtQuick.Layouts

ApplicationWindow {
    id: win
    width: 1040
    height: 800
    minimumWidth: 700
    minimumHeight: 560
    visible: true
    title: qsTr("Hoard Generator")
    color: "#17191d"

    Material.theme: Material.Dark
    Material.accent: theme.accent
    Material.roundedScale: theme.radius > 0
                           ? Math.min(theme.radius, Material.FullScale) : Material.NotRounded

    property bool helpVisible: false

    function rarityName(rarity) {
        switch (rarity) {
        case "common": return qsTr("common")
        case "uncommon": return qsTr("uncommon")
        case "rare": return qsTr("rare")
        case "very rare": return qsTr("very rare")
        case "legendary": return qsTr("legendary")
        default: return rarity
        }
    }

    function priceBasisName(basis) {
        if (basis === "price guide")
            return qsTr("Price guide")
        if (basis === "rarity estimate")
            return qsTr("Rarity estimate")
        return basis
    }

    function formatNumber(value, decimals) {
        return Number(value).toLocaleString(Qt.locale(translator.language), "f", decimals)
    }

    function generate() {
        backend.generate(encounters.text)
    }

    Shortcut {
        sequence: "?"
        context: Qt.ApplicationShortcut
        onActivated: win.helpVisible = !win.helpVisible
    }
    Shortcut {
        sequence: "Q"
        context: Qt.ApplicationShortcut
        enabled: !encounters.activeFocus
        onActivated: Qt.quit()
    }
    Shortcut {
        sequence: "Space"
        context: Qt.ApplicationShortcut
        enabled: !encounters.activeFocus && backend.catalogReady
        onActivated: win.generate()
    }
    Shortcut {
        sequence: "Ctrl+Return"
        context: Qt.ApplicationShortcut
        enabled: backend.catalogReady
        onActivated: win.generate()
    }

    Item {
        anchors.fill: parent
        LayoutMirroring.enabled: translator.rightToLeft
        LayoutMirroring.childrenInherit: true

        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 24
            spacing: 16

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    Label {
                        text: qsTr("Hoard Generator")
                        font.pixelSize: 30
                        font.weight: Font.DemiBold
                        color: "#f0e9d8"
                    }
                    Label {
                        text: qsTr("Treasure for the creatures your party defeated")
                        color: "#a9aaad"
                        wrapMode: Text.Wrap
                    }
                }

                ToolButton {
                    text: "?"
                    font.pixelSize: 20
                    Accessible.name: qsTr("Keyboard shortcuts")
                    onClicked: win.helpVisible = true
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: formLayout.implicitHeight + 36
                color: "#22252a"
                radius: theme.radius
                border.color: "#383c42"

                ColumnLayout {
                    id: formLayout
                    anchors.fill: parent
                    anchors.margins: 18
                    spacing: 10

                    Label {
                        text: qsTr("Monster groups")
                        font.weight: Font.DemiBold
                    }
                    TextArea {
                        id: encounters
                        Layout.fillWidth: true
                        Layout.preferredHeight: 90
                        text: "1x CR 4\n1x CR 8\n1x CR 14"
                        wrapMode: TextEdit.Wrap
                        selectByMouse: true
                        Accessible.description: qsTr("Add one monster group per line, or separate groups with commas.")
                    }
                    Label {
                        Layout.fillWidth: true
                        text: qsTr("Examples: CR 3, 2x CR 1/4, 4 x 7")
                        color: "#a9aaad"
                        font.pixelSize: 12
                        wrapMode: Text.Wrap
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12
                        Button {
                            text: qsTr("Generate hoard")
                            highlighted: true
                            enabled: backend.catalogReady
                            onClicked: win.generate()
                        }
                        Button {
                            text: qsTr("Export as text...")
                            enabled: backend.hoards.length > 0
                            Accessible.name: qsTr("Export hoard as text")
                            onClicked: exportDialog.open()
                        }
                        Label {
                            Layout.fillWidth: true
                            text: backend.status
                            color: backend.statusError ? "#ff8a80" : "#b9c9ae"
                            wrapMode: Text.Wrap
                        }
                    }
                }
            }

            ScrollView {
                id: resultsView
                Layout.fillWidth: true
                Layout.fillHeight: true
                clip: true
                contentWidth: availableWidth
                ScrollBar.vertical.policy: ScrollBar.AsNeeded

                Column {
                    width: resultsView.availableWidth
                    spacing: 14
                    bottomPadding: 8

                    Repeater {
                        model: backend.hoards

                        delegate: Rectangle {
                            required property var modelData
                            width: resultsView.availableWidth
                            implicitHeight: hoardContent.implicitHeight + 30
                            color: "#22252a"
                            radius: theme.radius
                            border.color: "#383c42"

                            ColumnLayout {
                                id: hoardContent
                                anchors.fill: parent
                                anchors.margins: 16
                                spacing: 12

                                Label {
                                    text: qsTr(modelData.tierLabel)
                                    color: theme.accent
                                    font.pixelSize: 20
                                    font.weight: Font.DemiBold
                                }

                                GridLayout {
                                    Layout.fillWidth: true
                                    columns: width < 600 ? 1 : 2
                                    columnSpacing: 18
                                    rowSpacing: 12

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 6
                                        Label {
                                            text: qsTr("Coinage")
                                            font.weight: Font.DemiBold
                                        }
                                        Repeater {
                                            model: modelData.coins
                                            delegate: RowLayout {
                                                required property var modelData
                                                Layout.fillWidth: true
                                                Label {
                                                    Layout.fillWidth: true
                                                    text: qsTr("%1 · %2% chance")
                                                          .arg(qsTr(modelData.name))
                                                          .arg(modelData.chance)
                                                    color: "#b9bac0"
                                                    wrapMode: Text.Wrap
                                                }
                                                Label {
                                                    text: modelData.amount > 0
                                                          ? win.formatNumber(modelData.amount, 0) + " " + modelData.key
                                                          : qsTr("None · rolled %1").arg(modelData.roll)
                                                    horizontalAlignment: Text.AlignRight
                                                    color: "#f0e9d8"
                                                }
                                            }
                                        }
                                    }

                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 6
                                        Label {
                                            text: qsTr("Gems · %1% chance").arg(modelData.gemChance)
                                            font.weight: Font.DemiBold
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            visible: modelData.gems.length === 0
                                            text: qsTr("None · rolled %1").arg(modelData.gemRoll)
                                            color: "#a9aaad"
                                        }
                                        Repeater {
                                            model: modelData.gems
                                            delegate: RowLayout {
                                                required property var modelData
                                                Layout.fillWidth: true
                                                Label {
                                                    Layout.fillWidth: true
                                                    text: qsTr("%1 · %2").arg(modelData.name).arg(modelData.type)
                                                    color: "#b9bac0"
                                                    wrapMode: Text.Wrap
                                                }
                                                Label {
                                                    text: qsTr("%1 gp").arg(win.formatNumber(modelData.valueGp, 0))
                                                    color: "#f0e9d8"
                                                }
                                            }
                                        }
                                    }
                                }

                                Rectangle {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 1
                                    color: "#383c42"
                                }

                                Label {
                                    text: qsTr("Creature Magic Items")
                                    font.pixelSize: 18
                                    font.weight: Font.DemiBold
                                }

                                Repeater {
                                    model: modelData.groups
                                    delegate: Rectangle {
                                        required property var modelData
                                        Layout.fillWidth: true
                                        implicitHeight: creatureContent.implicitHeight + 20
                                        color: "#1c1e22"
                                        radius: Math.min(4, theme.radius)

                                        ColumnLayout {
                                            id: creatureContent
                                            anchors.fill: parent
                                            anchors.margins: 10
                                            spacing: 9

                                            Label {
                                                Layout.fillWidth: true
                                                text: qsTr("CR %1 — %2/%3 creatures found with items · %4 total · %5% chance each · typical %6 %7")
                                                      .arg(modelData.crLabel)
                                                      .arg(modelData.creaturesWithItems)
                                                      .arg(modelData.count)
                                                      .arg(win.formatNumber(modelData.totalItems, 0))
                                                      .arg(win.formatNumber(modelData.chance, 1))
                                                      .arg(modelData.expectedItems)
                                                      .arg(win.rarityName(modelData.rarity))
                                                color: "#a9aaad"
                                                wrapMode: Text.Wrap
                                            }

                                            Label {
                                                Layout.fillWidth: true
                                                visible: modelData.drops.length === 0
                                                text: qsTr("No creature in this group carried a magic item.")
                                                color: "#a9aaad"
                                                wrapMode: Text.Wrap
                                            }

                                            Repeater {
                                                model: modelData.drops
                                                delegate: ColumnLayout {
                                                    required property var modelData
                                                    Layout.fillWidth: true
                                                    spacing: 6

                                                    Rectangle {
                                                        Layout.fillWidth: true
                                                        Layout.preferredHeight: 1
                                                        color: "#383c42"
                                                        visible: index > 0
                                                    }

                                                    Label {
                                                        Layout.fillWidth: true
                                                        text: modelData.count > 1
                                                              ? qsTr("%1 × %2").arg(modelData.name).arg(modelData.count)
                                                              : modelData.name
                                                        font.pixelSize: 17
                                                        font.weight: Font.DemiBold
                                                        color: "#f0e9d8"
                                                        wrapMode: Text.Wrap
                                                    }

                                                    Label {
                                                        Layout.fillWidth: true
                                                        text: {
                                                            const range = modelData.priceRange;
                                                            const value = range.length > 1 && range[0] !== range[1]
                                                                          ? qsTr("%1–%2 gp").arg(win.formatNumber(range[0], 0)).arg(win.formatNumber(range[1], 0))
                                                                          : (modelData.priceBasis === "rarity estimate" ? "~" : "")
                                                                            + win.formatNumber(modelData.price, 0) + " gp";
                                                            return qsTr("%1 · %2 · %3 · %4")
                                                                .arg(qsTr(modelData.type))
                                                                .arg(win.rarityName(modelData.rarity))
                                                                .arg(value)
                                                                .arg(win.priceBasisName(modelData.priceBasis));
                                                        }
                                                        color: theme.accent
                                                        font.pixelSize: 12
                                                        wrapMode: Text.Wrap
                                                    }

                                                    Label {
                                                        Layout.fillWidth: true
                                                        text: modelData.description
                                                        color: "#c5c6ca"
                                                        wrapMode: Text.Wrap
                                                        lineHeight: 1.15
                                                        visible: modelData.description.length > 0
                                                    }
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    FileDialog {
        id: exportDialog
        title: qsTr("Export hoard as text")
        fileMode: FileDialog.SaveFile
        nameFilters: [qsTr("Text files (*.txt)"), qsTr("All files (*)")]
        defaultSuffix: "txt"
        onAccepted: backend.exportHoard(selectedFile)
    }

    Dialog {
        id: helpDialog
        anchors.centerIn: parent
        width: Math.min(parent.width - 40, 480)
        modal: true
        title: qsTr("Keyboard shortcuts")
        standardButtons: Dialog.Close
        Material.roundedScale: theme.radius > 0
                               ? Math.min(theme.radius, Material.FullScale) : Material.NotRounded
        onOpened: win.helpVisible = true
        onClosed: win.helpVisible = false

        ColumnLayout {
            width: parent.width
            spacing: 10
            Label { text: qsTr("Space"); font.bold: true }
            Label { text: qsTr("Generate a hoard when the input is not focused."); wrapMode: Text.Wrap }
            Label { text: qsTr("Ctrl+Enter"); font.bold: true }
            Label { text: qsTr("Generate a hoard from the input."); wrapMode: Text.Wrap }
            Label { text: qsTr("?"); font.bold: true }
            Label { text: qsTr("Show or hide this help."); wrapMode: Text.Wrap }
            Label { text: qsTr("Q"); font.bold: true }
            Label { text: qsTr("Quit the app when the input is not focused."); wrapMode: Text.Wrap }
        }
    }

    onHelpVisibleChanged: {
        if (helpVisible)
            helpDialog.open();
        else
            helpDialog.close();
    }
}
