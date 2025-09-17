import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs
import QtQuick.Controls.Material

Window {
    id: root
    width: 1536
    height: 864
    visible: true
    title: qsTr("Nano Banana Image Gen")

    Material.theme: Material.Light
    Material.accent: Material.Blue

    property string currentImagePath: ""

    BusyIndicator {
        id: busyIndicator
        anchors.centerIn: parent
        running: false
    }

    Dialog {
        id: errorDialog
        title: "Error"
        modal: true
        width: Math.min(root.width * 0.8, 600)

        property string errorText: ""
        property bool copyButtonVisible: false

        Text {
            text: errorDialog.errorText
            width: parent.width
            wrapMode: Text.Wrap
        }

        footer: DialogButtonBox {
            Button {
                text: "Copy"
                visible: errorDialog.copyButtonVisible
                onClicked: {

                    geminiHandler.copyToClipboard(errorDialog.errorText)
                }
            }
            Button {
                text: "Ok"
                highlighted: true
                onClicked: errorDialog.close()
                DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
            }
        }
    }


    Connections {
        target: geminiHandler
        function onGenerationStarted() {
            busyIndicator.running = true;
            generateButton.enabled = false;
        }
        function onGenerationFinished(imagePath) {
            busyIndicator.running = false;
            generateButton.enabled = true;
            if (!imagePath.startsWith("file:///")) {
                if (imagePath.startsWith("/")) {
                    previewImage.source = "file://" + imagePath
                } else {
                    previewImage.source = "file:///" + imagePath
                }
            } else {
                previewImage.source = imagePath
            }
            outputStatusLabel.text = "Saved to: " + imagePath.replace("file:///", "")
        }
        function onGenerationError(errorString, isCopyable) {
            busyIndicator.running = false;
            generateButton.enabled = true;
            errorDialog.errorText = errorString;
            errorDialog.copyButtonVisible = isCopyable;
            errorDialog.open();
        }
    }

    FileDialog {
        id: fileDialog
        title: "Please choose an image file"
        nameFilters: ["Image files (*.jpg *.jpeg *.png)"]
        onAccepted: {
            var path = selectedFile.toString()
            if (Qt.platform.os === "windows") {
                path = path.replace("file:///", "")
            } else {
                path = path.replace("file://", "")
            }
            geminiHandler.inputImagePath = path
            selectedImagePathLabel.text = "Image: " + path;
        }
    }

    FolderDialog {
        id: folderDialog
        title: "Please choose an output folder"
        onAccepted: {
            var path = selectedFolder.toString()
            if (Qt.platform.os === "windows") {
                path = path.replace("file:///", "")
            } else {
                path = path.replace("file://", "")
            }
            geminiHandler.outputPath = path
            outputPathField.text = path
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.margins: 10

        ScrollView {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.fillHeight: true
            clip: true

            ColumnLayout {
                width: parent.width

                Label {
                    text: "API Key"
                    font.bold: true
                }
                TextField {
                    id: apiKeyField
                    Layout.fillWidth: true
                    placeholderText: "Enter your Gemini API Key"
                    echoMode: TextInput.Password
                    text: geminiHandler ? geminiHandler.apiKey : ""
                    onTextChanged: if (geminiHandler) geminiHandler.apiKey = text
                }
                Label {
                    text: "Project ID"
                    font.bold: true
                    topPadding: 10
                }
                TextField {
                    id: projectIdField
                    Layout.fillWidth: true
                    placeholderText: "Enter your Google Cloud Project ID"
                    text: geminiHandler ? geminiHandler.projectId : ""
                    onTextChanged: if (geminiHandler) geminiHandler.projectId = text
                }

                Label {
                    text: "Model"
                    font.bold: true
                    topPadding: 10
                }
                ComboBox {
                    id: modelComboBox
                    Layout.fillWidth: true
                    model: [
                        "Gemini 2.5 Flash",
                        "Imagen 4.0 Generate",
                        "Imagen 4.0 Ultra",
                        "Imagen 4.0 Fast",
                        "Imagen 3.0 Generate"
                    ]
                    currentIndex: geminiHandler ? geminiHandler.currentModel : 0
                    onCurrentIndexChanged: {
                        if (geminiHandler) {
                            geminiHandler.currentModel = currentIndex
                        }
                    }
                }

                Label {
                    text: "Input Picture (Optional)"
                    font.bold: true
                    topPadding: 10
                }
                RowLayout {
                    Button {
                        text: "Select Image..."
                        onClicked: fileDialog.open()
                    }
                    Button {
                        text: "Clear Image"
                        enabled: geminiHandler ? geminiHandler.inputImagePath !== "" : false
                        onClicked: {
                            if (geminiHandler) {
                                geminiHandler.inputImagePath = "";
                            }
                            selectedImagePathLabel.text = "Image: None";
                        }
                    }
                }
                Label {
                    id: selectedImagePathLabel
                    text: "Image: None"
                    wrapMode: Text.WrapAnywhere
                    font.italic: true
                }


                Label {
                    text: "Prompt"
                    font.bold: true
                    topPadding: 10
                }
                TextArea {
                    id: promptArea
                    Layout.fillWidth: true
                    Layout.minimumHeight: 200
                    Layout.preferredHeight: 250
                    placeholderText: "Describe the image you want to create or edit..."
                    wrapMode: Text.WordWrap
                    text: geminiHandler ? geminiHandler.promptText : ""
                    onTextChanged: if (geminiHandler) geminiHandler.promptText = text
                }

                Label {
                    text: "Output Path"
                    font.bold: true
                    topPadding: 10
                }

                RowLayout{
                    TextField {
                        id: outputPathField
                        Layout.fillWidth: true
                        placeholderText: "Select a folder to save images"
                        text: geminiHandler ? geminiHandler.outputPath : ""
                        onTextChanged: if (geminiHandler) geminiHandler.outputPath = text
                    }
                    Button {
                        text: "Browse..."
                        onClicked: folderDialog.open()
                    }
                }

                Button {
                    id: generateButton
                    text: "Generate Image"
                    Layout.alignment: Qt.AlignHCenter
                    Layout.topMargin: 20
                    highlighted: true
                    onClicked: {
                        if (geminiHandler) {
                            geminiHandler.generateImage()
                        }
                    }
                }
            }
        }

        Frame {
            Layout.fillWidth: true
            Layout.preferredWidth: 2
            Layout.fillHeight: true
            ColumnLayout {
                anchors.fill: parent
                anchors.margins: 5

                Image {
                    id: previewImage
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    Layout.alignment: Qt.AlignCenter
                    source: ""
                    fillMode: Image.PreserveAspectFit
                }

                Label {
                    id: outputStatusLabel
                    Layout.fillWidth: true
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WrapAnywhere
                    text: "Generated image will appear here"
                }
            }
        }
    }
}
