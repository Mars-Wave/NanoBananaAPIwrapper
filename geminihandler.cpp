#include "geminihandler.h"
#include <QByteArray>
#include <QClipboard>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMimeDatabase>
#include <QNetworkRequest>
#include <QStandardPaths>

GeminiHandler::GeminiHandler(QObject *parent)
    : QObject{parent}
    , m_currentModel(Gemini_2_5_Flash)
    , m_networkManager(new QNetworkAccessManager(this))
{
    connect(m_networkManager,
            &QNetworkAccessManager::finished,
            this,
            &GeminiHandler::onReplyFinished);
    loadSettings();
}

QString GeminiHandler::apiKey() const
{
    return m_apiKey;
}

QString GeminiHandler::projectId() const
{
    return m_projectId;
}

void GeminiHandler::setProjectId(const QString &newProjectId)
{
    if (m_projectId == newProjectId)
        return;
    m_projectId = newProjectId;
    emit projectIdChanged();
}

void GeminiHandler::setApiKey(const QString &newApiKey)
{
    if (m_apiKey == newApiKey)
        return;
    m_apiKey = newApiKey;
    emit apiKeyChanged();
}

QString GeminiHandler::inputImagePath() const
{
    return m_inputImagePath;
}

void GeminiHandler::setInputImagePath(const QString &newInputImagePath)
{
    if (m_inputImagePath == newInputImagePath)
        return;
    m_inputImagePath = newInputImagePath;
    emit inputImagePathChanged();
}

QString GeminiHandler::promptText() const
{
    return m_promptText;
}

void GeminiHandler::setPromptText(const QString &newPromptText)
{
    if (m_promptText == newPromptText)
        return;
    m_promptText = newPromptText;
    emit promptTextChanged();
}

QString GeminiHandler::outputPath() const
{
    return m_outputPath;
}

void GeminiHandler::setOutputPath(const QString &newOutputPath)
{
    if (m_outputPath == newOutputPath)
        return;
    m_outputPath = newOutputPath;
    emit outputPathChanged();
}

GeminiHandler::Model GeminiHandler::currentModel() const
{
    return m_currentModel;
}

void GeminiHandler::setCurrentModel(Model newCurrentModel)
{
    if (m_currentModel == newCurrentModel)
        return;
    m_currentModel = newCurrentModel;
    emit currentModelChanged();
}

void GeminiHandler::copyToClipboard(const QString &text)
{
    QGuiApplication::clipboard()->setText(text);
}

void GeminiHandler::generateImage()
{
    if (m_apiKey.isEmpty()) {
        emit generationError("API Key is missing.", false);
        return;
    }
    if (m_promptText.isEmpty()) {
        emit generationError("Prompt text is missing.", false);
        return;
    }
    if (m_outputPath.isEmpty() || !QDir(m_outputPath).exists()) {
        emit generationError("A valid output path is required.", false);
        return;
    }
    if (m_currentModel != Gemini_2_5_Flash && m_projectId.isEmpty()) {
        emit generationError("Project ID is required for Imagen models.", false);
        return;
    }

    emit generationStarted();

    QJsonObject rootObject;
    QJsonArray contentsArray;
    QJsonObject contentObject;
    QJsonArray partsArray;

    QJsonObject textPart;
    textPart["text"] = m_promptText;
    partsArray.append(textPart);

    if (!m_inputImagePath.isEmpty()) {
        QFile imageFile(m_inputImagePath);
        if (imageFile.open(QIODevice::ReadOnly)) {
            QByteArray imageData = imageFile.readAll();
            QString mimeType = QMimeDatabase().mimeTypeForFile(m_inputImagePath).name();

            QJsonObject imagePart;
            QJsonObject inlineDataObject;
            inlineDataObject["mime_type"] = mimeType;
            inlineDataObject["data"] = QString::fromLatin1(imageData.toBase64());
            imagePart["inline_data"] = inlineDataObject;
            partsArray.append(imagePart);
        } else {
            emit generationError("Could not open the input image file.", true);
            return;
        }
    }

    contentObject["parts"] = partsArray;
    contentsArray.append(contentObject);
    rootObject["contents"] = contentsArray;

    QJsonDocument doc(rootObject);
    QByteArray jsonData = doc.toJson();

    QString modelName = getModelName(m_currentModel);
    QUrl url;

    if (m_currentModel == Gemini_2_5_Flash) {
        url.setUrl(
            QString("https://generativelanguage.googleapis.com/v1beta/models/%1:generateContent")
                .arg(modelName));
    } else {
        url.setUrl(QString("https://us-central1-aiplatform.googleapis.com/v1/projects/%1/locations/"
                           "us-central1/publishers/google/models/%1:predict")
                       .arg(m_projectId, modelName));
    }

    QNetworkRequest request(url);
    if (m_currentModel == Gemini_2_5_Flash) {
        request.setRawHeader("x-goog-api-key", m_apiKey.toUtf8());
    } else {
        request.setRawHeader("Authorization", ("Bearer " + m_apiKey).toUtf8());
    }
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");

    m_networkManager->post(request, jsonData);
}

void GeminiHandler::onReplyFinished(QNetworkReply *reply)
{
    if (reply->error() != QNetworkReply::NoError) {
        emit generationError("Network Error: " + reply->errorString() + "\n" + reply->readAll(),
                             true);
        reply->deleteLater();
        return;
    }

    QByteArray responseData = reply->readAll();
    QJsonDocument jsonResponse = QJsonDocument::fromJson(responseData);
    QJsonObject jsonObject = jsonResponse.object();

    if (jsonObject.contains("error")) {
        QString errorMsg = jsonObject["error"].toObject()["message"].toString();
        emit generationError("API Error: " + errorMsg, true);
        reply->deleteLater();
        return;
    }

    QJsonArray candidates = jsonObject["candidates"].toArray();
    if (!candidates.isEmpty()) {
        QJsonObject content = candidates[0].toObject()["content"].toObject();
        QJsonArray parts = content["parts"].toArray();
        for (const QJsonValue &partValue : std::as_const(parts)) {
            QJsonObject partObject = partValue.toObject();
            if (partObject.contains("inline_data")) {
                QString base64Data = partObject["inline_data"].toObject()["data"].toString();
                QByteArray imageData = QByteArray::fromBase64(base64Data.toUtf8());

                QString fileName = "generated_image_"
                                   + QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss")
                                   + ".png";
                QString fullPath = QDir(m_outputPath).filePath(fileName);

                QFile file(fullPath);
                if (file.open(QIODevice::WriteOnly)) {
                    file.write(imageData);
                    file.close();
                    emit generationFinished(fullPath);
                } else {
                    emit generationError("Failed to save image to disk.", true);
                }
                reply->deleteLater();
                return;
            }
        }
    }

    emit generationError("No image data found in the API response.", true);
    reply->deleteLater();
}

void GeminiHandler::saveSettings()
{
    QString settingsPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (settingsPath.isEmpty())
        return;

    QDir dir(settingsPath);
    if (!dir.exists()) {
        dir.mkpath(".");
    }

    QString settingsFile = dir.filePath("settings.dat");

    QJsonObject settingsObject;
    settingsObject["apiKey"] = m_apiKey;
    settingsObject["projectId"] = m_projectId;
    settingsObject["inputImagePath"] = m_inputImagePath;
    settingsObject["outputPath"] = m_outputPath;
    settingsObject["promptText"] = m_promptText;

    settingsObject["currentModel"] = static_cast<int>(m_currentModel);

    QJsonDocument doc(settingsObject);
    QByteArray data = doc.toJson();

    QFile file(settingsFile);
    if (file.open(QIODevice::WriteOnly)) {
        file.write(crypt(data));
        file.close();
    }
}

void GeminiHandler::loadSettings()
{
    QString settingsPath = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QString settingsFile = QDir(settingsPath).filePath("settings.dat");

    if (!QFile::exists(settingsFile))
        return;

    QFile file(settingsFile);
    if (file.open(QIODevice::ReadOnly)) {
        QByteArray encryptedData = file.readAll();
        file.close();

        QByteArray jsonData = crypt(encryptedData);
        QJsonDocument doc = QJsonDocument::fromJson(jsonData);
        QJsonObject settingsObject = doc.object();

        setApiKey(settingsObject["apiKey"].toString());
        setProjectId(settingsObject["projectId"].toString());
        setInputImagePath(settingsObject["inputImagePath"].toString());
        setOutputPath(settingsObject["outputPath"].toString());
        setPromptText(settingsObject["promptText"].toString());

        if (settingsObject.contains("currentModel")) {
            int modelIndex = settingsObject["currentModel"].toInt();
            setCurrentModel(static_cast<Model>(modelIndex));
        }
    }
}

QByteArray GeminiHandler::crypt(const QByteArray &data)
{
    QByteArray result = data;
    for (int i = 0; i < result.size(); ++i) {
        result[i] = result[i] ^ m_encryptionKey[i % m_encryptionKey.size()];
    }
    return result;
}

QString GeminiHandler::getModelName(Model model)
{
    switch (model) {
    case Gemini_2_5_Flash:
        return "gemini-2.5-flash-image-preview";
    case Imagen_4_0_Generate:
        return "imagen-4.0-generate-001";
    case Imagen_4_0_Ultra:
        return "imagen-4.0-ultra-generate-001";
    case Imagen_4_0_Fast:
        return "imagen-4.0-fast-generate-001";
    case Imagen_3_0_Generate:
        return "imagen-3.0-generate-001";
    default:
        return "gemini-2.5-flash-image-preview";
    }
}
