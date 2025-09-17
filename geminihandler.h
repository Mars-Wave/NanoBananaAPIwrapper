#ifndef GEMINIHANDLER_H
#define GEMINIHANDLER_H

#include <QObject>
#include <QString>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QUrl>

class GeminiHandler : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString apiKey READ apiKey WRITE setApiKey NOTIFY apiKeyChanged)
    Q_PROPERTY(QString projectId READ projectId WRITE setProjectId NOTIFY projectIdChanged)
    Q_PROPERTY(QString inputImagePath READ inputImagePath WRITE setInputImagePath NOTIFY inputImagePathChanged)
    Q_PROPERTY(QString promptText READ promptText WRITE setPromptText NOTIFY promptTextChanged)
    Q_PROPERTY(QString outputPath READ outputPath WRITE setOutputPath NOTIFY outputPathChanged)
    Q_PROPERTY(Model currentModel READ currentModel WRITE setCurrentModel NOTIFY currentModelChanged)

public:
    explicit GeminiHandler(QObject *parent = nullptr);

    enum Model {
        Gemini_2_5_Flash,
        Imagen_4_0_Generate,
        Imagen_4_0_Ultra,
        Imagen_4_0_Fast,
        Imagen_3_0_Generate
    };
    Q_ENUM(Model)

    QString apiKey() const;
    void setApiKey(const QString &newApiKey);

    QString projectId() const;
    void setProjectId(const QString &newProjectId);

    QString inputImagePath() const;
    void setInputImagePath(const QString &newInputImagePath);

    QString promptText() const;
    void setPromptText(const QString &newPromptText);

    QString outputPath() const;
    void setOutputPath(const QString &newOutputPath);

    Model currentModel() const;
    void setCurrentModel(Model newCurrentModel);

    Q_INVOKABLE void generateImage();
    Q_INVOKABLE void copyToClipboard(const QString &text);

signals:
    void apiKeyChanged();
    void projectIdChanged();
    void inputImagePathChanged();
    void promptTextChanged();
    void outputPathChanged();
    void currentModelChanged();

    void generationStarted();
    void generationFinished(const QString &imagePath);
    void generationError(const QString &errorString, bool isCopyable);

public slots:
    void saveSettings();
private slots:
    void onReplyFinished(QNetworkReply *reply);

private:
    void loadSettings();
    QString getModelName(Model model);
    QByteArray crypt(const QByteArray &data);

    QString m_apiKey;
    QString m_projectId;
    QString m_inputImagePath;
    QString m_promptText;
    QString m_outputPath;
    Model m_currentModel;
    QNetworkAccessManager *m_networkManager;
    const QByteArray m_encryptionKey = "a-very-secret-key-for-nano-banana";
};

#endif // GEMINIHANDLER_H
