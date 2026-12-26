#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <algorithm>
#include <utility>
#include <thread>
#include <chrono>

namespace {
class LambdaThreadPoolJob final : public juce::ThreadPoolJob {
public:
    explicit LambdaThreadPoolJob(std::function<void()> function)
        : juce::ThreadPoolJob("Galaxy Hunter One hosted VSTi loader"), task(std::move(function)) {}

    JobStatus runJob() override {
        if (task)
            task();
        return jobHasFinished;
    }

private:
    std::function<void()> task;
};
}

#if JUCE_WINDOWS
#include <windows.h>
#include <eh.h>

namespace {
// Dismiss visible modal windows created by the scanner worker while a third-party
// plug-in is being inspected. This watchdog runs independently, so it remains
// responsive even when findAllTypesForFile() is blocked by a plug-in dialog.
class ScanThreadWindowWatchdog {
public:
    explicit ScanThreadWindowWatchdog(DWORD ownerThread)
        : scannerThread(ownerThread), worker([this] {
            while (running.load()) {
                EnumThreadWindows(scannerThread, &closeVisibleWindow, 0);
                std::this_thread::sleep_for(std::chrono::milliseconds(100));
            }
        }) {}

    ~ScanThreadWindowWatchdog() {
        running.store(false);
        if (worker.joinable())
            worker.join();
    }

    ScanThreadWindowWatchdog(const ScanThreadWindowWatchdog&) = delete;
    ScanThreadWindowWatchdog& operator=(const ScanThreadWindowWatchdog&) = delete;

private:
    static BOOL CALLBACK closeVisibleWindow(HWND window, LPARAM) {
        if (IsWindowVisible(window))
            PostMessageW(window, WM_CLOSE, 0, 0);
        return TRUE;
    }

    DWORD scannerThread = 0;
    std::atomic<bool> running{ true };
    std::thread worker;
};

void invokeFindVst2TypesRaw(juce::AudioPluginFormat* vst2Format,
                            const juce::String* dllPath,
                            juce::OwnedArray<juce::PluginDescription>* descriptions) {
    vst2Format->findAllTypesForFile(*descriptions, *dllPath);
}

int safeFindVst2TypesSEH(juce::AudioPluginFormat* vst2Format,
                        const juce::String& dllPath,
                        juce::OwnedArray<juce::PluginDescription>& descriptions,
                        juce::CriticalSection& formatLock) {
    formatLock.enter();
    int sehCode = 0;
    const juce::String* pathPtr = &dllPath;
    auto* descPtr = &descriptions;
    __try {
        invokeFindVst2TypesRaw(vst2Format, pathPtr, descPtr);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        sehCode = static_cast<int>(GetExceptionCode());
    }
    formatLock.exit();
    return sehCode;
}

void invokeFindVst3TypesRaw(juce::AudioPluginFormat* vst3Format,
                            const juce::String* bundlePath,
                            juce::OwnedArray<juce::PluginDescription>* descriptions) {
    vst3Format->findAllTypesForFile(*descriptions, *bundlePath);
}

int safeFindVst3TypesSEH(juce::AudioPluginFormat* vst3Format,
                        const juce::String& bundlePath,
                        juce::OwnedArray<juce::PluginDescription>& descriptions,
                        juce::CriticalSection& formatLock) {
    formatLock.enter();
    int sehCode = 0;
    const juce::String* pathPtr = &bundlePath;
    auto* descPtr = &descriptions;
    __try {
        invokeFindVst3TypesRaw(vst3Format, pathPtr, descPtr);
    }
    __except (EXCEPTION_EXECUTE_HANDLER) {
        sehCode = static_cast<int>(GetExceptionCode());
    }
    formatLock.exit();
    return sehCode;
}
}
#endif

namespace {
bool looksLikeEffectPluginName(const juce::String& nameOrPath) {
    const auto lower = nameOrPath.toLowerCase();
    static constexpr const char* fxTokens[] = {
        "reverb", "delay", "echo", "chorus", "flanger", "phaser", "compressor",
        "limiter", "eq", "equalizer", "filter", "saturator", "distortion", "drive",
        "maximizer", "mastering", "meter", "analyzer", "tuner", "gate", "deesser",
        "valhalla", "fabfilter pro-q", "fabfilter pro-c", "fabfilter pro-r", "fabfilter pro-l",
        "izotope ozone", "izotope rx", "waves h-delay", "waves rcomp", "waves cla",
        "convolution", "ir ", "room", "hall", "plate", "transient", "exciter", "vocal",
        "fx", "effect", "effects", "amp", "cab", "cabinet", "sim", "bus", "glue",
        "stereo", "widener", "exciter", "enhancer", "multiband", "dyn", "comp"
    };
    for (const char* tok : fxTokens) {
        if (lower.contains(tok))
            return true;
    }
    return false;
}
}

void GalaxyHunterOneProcessor::setCurrentScanningPlugin(const juce::String& name) {
    const juce::ScopedLock lock(scanStatusLock);
    currentScanningPlugin = name;
}

juce::String GalaxyHunterOneProcessor::getCurrentScanningPlugin() const {
    const juce::ScopedLock lock(scanStatusLock);
    return currentScanningPlugin;
}

GalaxyHunterOneProcessor::GalaxyHunterOneProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true))
{
    loadLicenseState();
    pluginFormatManager.addDefaultFormats();
    for (auto& action : midiShortcutActionByNote) action.store(-1);

    for (int i = 0; i < 24; ++i) {
        tracks[i].muted.store(false);
        tracks[i].volume.store((i == 9) ? 0.9f : 0.75f);
        tracks[i].hostedPluginName.clear();
        tracks[i].recordArmed.store(false);
    }

    loadScanFoldersFromDisk();
    loadKnownPluginsFromDisk();
}

GalaxyHunterOneProcessor::~GalaxyHunterOneProcessor() {
    // Close every entry point before waiting for worker jobs. Invalidate queued loads
    // so a worker that finishes a slow VSTi initialisation cannot publish it at shutdown.
    stopTimer();
    pluginRestoreRequested.store(false);
    audioDevicePrepared.store(false);
    shuttingDown.store(true);
    requestStopPluginScan();
    for (size_t i = 0; i < pluginLoadGeneration.size(); ++i) {
        pluginLoadGeneration[i].fetch_add(1);
        pluginLoading[i].store(false);
    }

    // Jobs capture this processor, so they must finish before its members are destroyed.
    // Keep this lifetime barrier; abandoning these jobs would cause use-after-free.
    pluginScanThread.removeAllJobs(true, -1);
    pluginLoadThread.removeAllJobs(true, -1);
    clearAllHostedPlugins();
}

void GalaxyHunterOneProcessor::scanDefaultVst3PluginsAsync(bool onlyNew, std::function<void()> completion) {
    if (shuttingDown.load())
        return;

    pluginScanThread.addJob([this, onlyNew, completion = std::move(completion)]() mutable {
        if (shuttingDown.load())
            return;
        scanDefaultVst3Plugins(onlyNew);
        if (completion && !shuttingDown.load()) {
            juce::MessageManager::callAsync([completion = std::move(completion)]() mutable {
                completion();
            });
        }
    });
}

void GalaxyHunterOneProcessor::scanDefaultVst3Plugins(bool onlyNew) {
    if (shuttingDown.load() || isScanningPlugins.exchange(true))
        return;

    stopPluginScanRequested.store(false);
    if (shuttingDown.load()) {
        stopPluginScanRequested.store(true);
        isScanningPlugins.store(false);
        return;
    }
    lastPluginError.clear();
    scanFailureDetails.clear();
    setCurrentScanningPlugin(onlyNew ? "Preparing scan of new VSTi..." : "Preparing scan...");
#if JUCE_WINDOWS
    ScanThreadWindowWatchdog scanWindowWatchdog(GetCurrentThreadId());
#endif

    // A scanner-owned format manager keeps discovery isolated from the live
    // manager used by createPluginInstance() on the plugin-loading worker.
    juce::AudioPluginFormatManager scanFormatManager;
    scanFormatManager.addDefaultFormats();
    juce::CriticalSection scanFormatLock;

    juce::KnownPluginList discoveredInstruments;
    int inspectedModules = 0;
    int acceptedInstruments = 0;
    int rejectedEffects = 0;
    int failedModules = 0;

    int inspectedVst2 = 0;
    int acceptedVst2 = 0;
    int failedVst2 = 0;
    int skippedKnownVst3 = 0;
    int skippedKnownVst2 = 0;
    bool scanWasCancelled = false;

    const auto normaliseModulePath = [](juce::String path, bool isVst3) {
        path = juce::File(path).getFullPathName().replaceCharacter('\\', '/').toLowerCase();
        while (path.endsWithChar('/')) path = path.dropLastCharacters(1);
        // A VST3 bundle may be stored as its bundle path or as a binary inside that bundle.
        if (isVst3) {
            const int bundleEnd = path.indexOfIgnoreCase(".vst3");
            if (bundleEnd >= 0) path = path.substring(0, bundleEnd + 5);
        }
        return path;
    };
    const auto isKnownModule = [this, &normaliseModulePath](const juce::String& candidate, const juce::String& formatName) {
        const bool candidateIsVst3 = formatName.equalsIgnoreCase("VST3");
        const auto candidatePath = normaliseModulePath(candidate, candidateIsVst3);
        const juce::ScopedLock knownLock(pluginLoadLock);
        for (const auto& known : knownPlugins.getTypes()) {
            const bool knownIsVst3 = known.pluginFormatName.equalsIgnoreCase("VST3");
            const bool sameFormat = known.pluginFormatName.equalsIgnoreCase(formatName)
                || ((!candidateIsVst3 && !knownIsVst3)
                    && (known.pluginFormatName.equalsIgnoreCase("VST")
                        || known.pluginFormatName.equalsIgnoreCase("VST2"))
                    && (formatName.equalsIgnoreCase("VST") || formatName.equalsIgnoreCase("VST2")));
            if (!sameFormat) continue;
            if (known.fileOrIdentifier.equalsIgnoreCase(candidate)) return true;
            const auto knownPath = normaliseModulePath(known.fileOrIdentifier, candidateIsVst3);
            if (knownPath.isNotEmpty() && knownPath == candidatePath) return true;
        }
        return false;
    };

    try {
        // 1. Skanowanie VST3 (bezpieczne po moduleinfo.json)
        const bool hasConfigFile = getScanConfigFile().existsAsFile();
        juce::StringArray activeVst3Folders;
        {
            const juce::ScopedLock pathLock(pluginLoadLock);
            activeVst3Folders = vst3ScanFolders;
        }

        juce::FileSearchPath searchPaths;
        if (auto* vst3Format = [&]() -> juce::AudioPluginFormat* {
                for (int i = 0; i < scanFormatManager.getNumFormats(); ++i) {
                    auto* format = scanFormatManager.getFormat(i);
                    if (format != nullptr && format->getName().containsIgnoreCase("VST3"))
                        return format;
                }
                return nullptr;
            }()) {
            if (!hasConfigFile) {
                searchPaths = vst3Format->getDefaultLocationsToSearch();
#if JUCE_WINDOWS
                juce::File commonVst3(R"(C:\Program Files\Common Files\VST3)");
                if (commonVst3.isDirectory())
                    searchPaths.addIfNotAlreadyThere(commonVst3);
#endif
            }
            for (const auto& path : activeVst3Folders) {
                juce::File folder(path);
                if (folder.isDirectory())
                    searchPaths.addIfNotAlreadyThere(folder);
            }

            const auto candidates = (activeVst3Folders.isEmpty() && hasConfigFile)
                ? juce::StringArray{}
                : vst3Format->searchPathsForPlugins(searchPaths, true, false);
            for (const auto& candidate : candidates) {
                if ((stopPluginScanRequested.load() || shuttingDown.load())) { scanWasCancelled = true; break; }
                if (onlyNew && isKnownModule(candidate, "VST3")) {
                    ++skippedKnownVst3;
                    continue;
                }
                ++inspectedModules;
                setCurrentScanningPlugin("VST3: " + juce::File(candidate).getFileName());
                try {
                    juce::File moduleFile(candidate);
                    juce::File moduleInfo;
                    const auto checkMetadata = [&moduleInfo](const juce::File& bundle) {
                        if (moduleInfo.existsAsFile()) return;
                        const auto possible = bundle.getChildFile("Contents")
                            .getChildFile("Resources").getChildFile("moduleinfo.json");
                        if (possible.existsAsFile()) moduleInfo = possible;
                    };
                    checkMetadata(moduleFile);
                    auto ancestor = moduleFile.getParentDirectory();
                    for (int depth = 0; depth < 3; ++depth) {
                        checkMetadata(ancestor);
                        ancestor = ancestor.getParentDirectory();
                    }

                    bool skipAsEffectFromMetadata = looksLikeEffectPluginName(candidate);
                    if (moduleInfo.existsAsFile()) {
                        const auto metadata = moduleInfo.loadFileAsString();
                        if (metadata.isNotEmpty()) {
                            const bool hasInstrument = metadata.containsIgnoreCase("Instrument");
                            const bool hasFx = metadata.containsIgnoreCase("Fx")
                                || metadata.containsIgnoreCase("Audio Module Class");
                            if (!hasInstrument && hasFx)
                                skipAsEffectFromMetadata = true;
                        }
                    }
                    if (skipAsEffectFromMetadata) {
                        ++rejectedEffects;
                        continue;
                    }

                    juce::OwnedArray<juce::PluginDescription> descriptions;
                    int sehCode = 0;
#if JUCE_WINDOWS
                    const UINT prevErrorMode = SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
                    sehCode = safeFindVst3TypesSEH(vst3Format, candidate, descriptions, scanFormatLock);
                    SetErrorMode(prevErrorMode);
#else
                    {
                        const juce::ScopedLock formatLock(scanFormatLock);
                        vst3Format->findAllTypesForFile(descriptions, candidate);
                    }
#endif
                    if (sehCode != 0) {
                        scanFailureDetails = "VST3 plugin caused a Windows exception: "
                            + juce::File(candidate).getFileName()
                            + " | Path: " + candidate
                            + " | Exception: 0x" + juce::String::toHexString(sehCode);
                        lastPluginError = scanFailureDetails;
                        ++failedModules;
                        break;
                    }

                    for (const auto* description : descriptions) {
                        if (description == nullptr)
                            continue;
                        if (description->isInstrument) {
                            discoveredInstruments.addType(*description);
                            ++acceptedInstruments;
                        } else {
                            ++rejectedEffects;
                        }
                    }
                } catch (...) {
                    scanFailureDetails = "VST3 plugin scan failed: "
                        + juce::File(candidate).getFileName() + " | Path: " + candidate
                        + " | C++ exception.";
                    lastPluginError = scanFailureDetails;
                    ++failedModules;
                    break;
                }
            }
        } else {
            lastPluginError = "VST3 format not found in JUCE.";
        }

#if defined(UNIVERSAL_ARRANGER_HAS_VST2) && UNIVERSAL_ARRANGER_HAS_VST2
        // 2. Skanowanie VST2 (.dll); pomiń tę fazę, jeśli użytkownik zatrzymał skanowanie VST3.
        if (scanFailureDetails.isEmpty() && !(stopPluginScanRequested.load() || shuttingDown.load())) if (auto* vst2Format = [&]() -> juce::AudioPluginFormat* {
                for (int i = 0; i < scanFormatManager.getNumFormats(); ++i) {
                    auto* format = scanFormatManager.getFormat(i);
                    if (format != nullptr
                        && format->getName().equalsIgnoreCase("VST"))
                        return format;
                }
                return nullptr;
            }()) {
            juce::FileSearchPath vst2Paths = vst2Format->getDefaultLocationsToSearch();
            {
                const juce::ScopedLock pathLock(pluginLoadLock);
                for (const auto& path : vst2ScanFolders) {
                    juce::File folder(path);
                    if (folder.isDirectory())
                        vst2Paths.addIfNotAlreadyThere(folder);
                }
            }

            const auto dllCandidates = vst2Format->searchPathsForPlugins(vst2Paths, true, false);
            for (const auto& candidate : dllCandidates) {
                if ((stopPluginScanRequested.load() || shuttingDown.load())) { scanWasCancelled = true; break; }
                if (onlyNew && isKnownModule(candidate, "VST")) {
                    ++skippedKnownVst2;
                    continue;
                }
                ++inspectedVst2;
                const auto dllName = juce::File(candidate).getFileName();
                setCurrentScanningPlugin("VST2: " + dllName);
                if (looksLikeEffectPluginName(candidate)) {
                    ++rejectedEffects;
                    continue;
                }
                try {
                    juce::OwnedArray<juce::PluginDescription> descriptions;
                    int sehCode = 0;
#if JUCE_WINDOWS
                    const UINT prevErrorMode = SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
                    sehCode = safeFindVst2TypesSEH(vst2Format, candidate, descriptions, scanFormatLock);
                    SetErrorMode(prevErrorMode);
#else
                    {
                        const juce::ScopedLock formatLock(scanFormatLock);
                        vst2Format->findAllTypesForFile(descriptions, candidate);
                    }
#endif
                    if (sehCode != 0) {
                        ++failedVst2;
                        scanFailureDetails = "VST2 plugin caused a Windows exception: "
                            + dllName + " | Path: " + candidate
                            + " | Exception: 0x" + juce::String::toHexString(sehCode);
                        lastPluginError = scanFailureDetails;
                        break;
                    }
                    for (const auto* description : descriptions) {
                        if (description == nullptr)
                            continue;
                        if (description->isInstrument) {
                            discoveredInstruments.addType(*description);
                            ++acceptedVst2;
                        } else {
                            ++rejectedEffects;
                        }
                    }
                } catch (...) {
                    ++failedVst2;
                    scanFailureDetails = "VST2 plugin scan failed: " + dllName
                        + " | Path: " + candidate + " | C++ exception.";
                    lastPluginError = scanFailureDetails;
                    break;
                }
            }
        }
#endif
    } catch (...) {
        lastPluginError = "VST3/VST2 scan aborted due to format or file error.";
    }

    scanWasCancelled = scanWasCancelled || (stopPluginScanRequested.load() || shuttingDown.load());

    {
        const juce::ScopedLock publishLock(pluginLoadLock);
        for (const auto& description : discoveredInstruments.getTypes())
            knownPlugins.addType(description);
        filterKnownPluginsToInstrumentsOnly();
    }
    saveKnownPluginsToDisk();

    const juce::String failureNote = scanFailureDetails.isNotEmpty()
        ? (" | SCAN HALTED: " + scanFailureDetails) : "";
    lastPluginError = juce::String(onlyNew ? "NEW VSTi SCAN | " : "")
        + juce::String(scanWasCancelled ? "STOPPED BY USER | " : "")
        + "VST3: " + juce::String(acceptedInstruments) + "/" + juce::String(inspectedModules) + " (err:" + juce::String(failedModules) + ")"
        + " | VST2: " + juce::String(acceptedVst2) + "/" + juce::String(inspectedVst2) + " (err:" + juce::String(failedVst2) + ")"
        + " | skipped existing: " + juce::String(skippedKnownVst3 + skippedKnownVst2)
        + " | fx:" + juce::String(rejectedEffects) + failureNote;

    setCurrentScanningPlugin("");
    isScanningPlugins.store(false);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new GalaxyHunterOneProcessor();
}


juce::File GalaxyHunterOneProcessor::getScanConfigFile() {
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("UniversalArranger")
        .getChildFile("scan_folders.xml");
}

juce::File GalaxyHunterOneProcessor::getKnownPluginsFile() {
    return juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("UniversalArranger")
        .getChildFile("known_plugins.xml");
}

juce::String GalaxyHunterOneProcessor::getTrackLabel(int trackIndex) {
    static constexpr const char* labels[24] = {
        "T1", "T2", "T3", "T4", "T5", "T6", "T7", "T8",
        "MIDI 1", "MIDI 2", "MIDI 3", "MIDI 4", "MIDI 5", "MIDI 6", "MIDI 7", "MIDI 8",
        "MIDI 9", "MIDI 10", "MIDI 11", "MIDI 12", "MIDI 13", "MIDI 14", "MIDI 15", "MIDI 16"
    };
    return labels[juce::jlimit(0, 23, trackIndex)];
}

juce::String GalaxyHunterOneProcessor::getGalaxyTrackLabel(int trackIndex) {
    return getTrackLabel(trackIndex);
}

void GalaxyHunterOneProcessor::addVst3ScanFolder(const juce::File& folder) {
    if (!folder.isDirectory()) return;
    const juce::ScopedLock lock(pluginLoadLock);
    vst3ScanFolders.addIfNotAlreadyThere(folder.getFullPathName());
    saveScanFoldersToDisk();
}

void GalaxyHunterOneProcessor::addVst2ScanFolder(const juce::File& folder) {
    if (!folder.isDirectory()) return;
    const juce::ScopedLock lock(pluginLoadLock);
    vst2ScanFolders.addIfNotAlreadyThere(folder.getFullPathName());
    saveScanFoldersToDisk();
}

void GalaxyHunterOneProcessor::removeScanFolder(bool isVst3, int index) {
    const juce::ScopedLock lock(pluginLoadLock);
    auto& arr = isVst3 ? vst3ScanFolders : vst2ScanFolders;
    if (index >= 0 && index < arr.size()) {
        arr.remove(index);
        saveScanFoldersToDisk();
    }
}

void GalaxyHunterOneProcessor::saveScanFoldersToDisk() const {
    const auto file = getScanConfigFile();
    file.getParentDirectory().createDirectory();
    juce::XmlElement root("ScanFolders");
    auto* vst3El = root.createNewChildElement("VST3");
    for (const auto& p : vst3ScanFolders) {
        auto* item = vst3El->createNewChildElement("Folder");
        item->setAttribute("path", p);
    }
    auto* vst2El = root.createNewChildElement("VST2");
    for (const auto& p : vst2ScanFolders) {
        auto* item = vst2El->createNewChildElement("Folder");
        item->setAttribute("path", p);
    }
    root.writeTo(file);
}

void GalaxyHunterOneProcessor::loadScanFoldersFromDisk() {
    const auto file = getScanConfigFile();
    if (!file.existsAsFile()) return;
    auto xml = juce::parseXML(file);
    if (xml == nullptr) return;
    const juce::ScopedLock lock(pluginLoadLock);
    vst3ScanFolders.clear();
    vst2ScanFolders.clear();
    if (auto* vst3El = xml->getChildByName("VST3")) {
        for (auto* item : vst3El->getChildIterator()) {
            const auto p = item->getStringAttribute("path");
            if (p.isNotEmpty()) vst3ScanFolders.addIfNotAlreadyThere(p);
        }
    }
    if (auto* vst2El = xml->getChildByName("VST2")) {
        for (auto* item : vst2El->getChildIterator()) {
            const auto p = item->getStringAttribute("path");
            if (p.isNotEmpty()) vst2ScanFolders.addIfNotAlreadyThere(p);
        }
    }
}

void GalaxyHunterOneProcessor::saveKnownPluginsToDisk() const {
    const auto file = getKnownPluginsFile();
    file.getParentDirectory().createDirectory();
    if (auto xml = knownPlugins.createXml())
        xml->writeTo(file);
}

void GalaxyHunterOneProcessor::loadKnownPluginsFromDisk() {
    const auto file = getKnownPluginsFile();
    if (!file.existsAsFile()) return;
    if (auto xml = juce::parseXML(file)) {
        knownPlugins.recreateFromXml(*xml);
        filterKnownPluginsToInstrumentsOnly();
    }
}

bool GalaxyHunterOneProcessor::isInstrumentPlugin(const juce::PluginDescription& desc) {
    return desc.isInstrument;
}

void GalaxyHunterOneProcessor::filterKnownPluginsToInstrumentsOnly() {
    std::vector<juce::PluginDescription> toRemove;
    for (const auto& desc : knownPlugins.getTypes()) {
        if (!desc.isInstrument || looksLikeEffectPluginName(desc.name))
            toRemove.push_back(desc);
    }
    for (const auto& desc : toRemove)
        knownPlugins.removeType(desc);
}

bool GalaxyHunterOneProcessor::loadPluginForTrack(int trackIndex, const juce::PluginDescription& desc,
                                                std::function<void(bool, juce::String)> completion) {
    if (trackIndex < 0 || trackIndex >= 24 || shuttingDown.load()) {
        if (completion) completion(false, "Plugin loading is unavailable during shutdown.");
        return false;
    }

    const auto index = static_cast<size_t>(trackIndex);
    const auto generation = pluginLoadGeneration[index].fetch_add(1) + 1;
    pluginLoading[index].store(true);

    // Publish the selected plug-in identity before asynchronous instantiation starts.
    // Keep a pending state only when it belongs to this exact plug-in identity.
    {
        const juce::ScopedLock useLock(tracks[index].pluginUseLock);
        const juce::ScopedLock instanceLock(pluginInstanceLock);
        auto& slot = tracks[index];
        const auto identifier = desc.createIdentifierString();
        if (slot.pendingPluginStateBase64.isNotEmpty()
            && slot.pendingPluginStateIdentifier.isNotEmpty()
            && slot.pendingPluginStateIdentifier != identifier) {
            slot.pendingPluginStateBase64.clear();
            slot.pendingPluginStateIdentifier.clear();
        }
        slot.hostedPluginName = desc.name;
        slot.hostedPluginIdentifier = identifier;
        if (auto descriptionXml = desc.createXml())
            slot.hostedPluginDescriptionXml = descriptionXml->toString();
    }

    pluginLoadThread.addJob([this, trackIndex, index, generation, desc, completion = std::move(completion)]() mutable {
        juce::String errorMessage;
        std::unique_ptr<juce::AudioPluginInstance> instance;
        bool instancePrepared = false;

        if (!shuttingDown.load() && pluginLoadGeneration[index].load() == generation) {
            const juce::ScopedLock formatLock(pluginLoadLock);
            if (!shuttingDown.load() && pluginLoadGeneration[index].load() == generation)
                instance = pluginFormatManager.createPluginInstance(desc, currentSampleRate, currentBlockSize, errorMessage);
        }

        bool ok = false;
        std::unique_ptr<juce::AudioPluginInstance> previousInstance;
        bool previousWasPrepared = false;

        if (instance != nullptr && !shuttingDown.load()
            && pluginLoadGeneration[index].load() == generation) {
            instance->enableAllBuses();
            instance->setPlayConfigDetails(0, 2, currentSampleRate, currentBlockSize);
            instance->prepareToPlay(currentSampleRate, currentBlockSize);
            instancePrepared = true;

            auto& slot = tracks[index];
            juce::AudioPluginInstance* publishedInstance = nullptr;
            juce::String pendingStateToApply;
            {
                const juce::ScopedLock useLock(slot.pluginUseLock);
                {
                    const juce::ScopedLock instanceLock(pluginInstanceLock);
                    // A remove/reload request may have arrived while createPluginInstance/prepareToPlay ran.
                    if (!shuttingDown.load() && pluginLoadGeneration[index].load() == generation) {
                        // Detach the old VSTi while protected, but release/destroy it after
                        // unlocking: third-party plug-in teardown must not block audio-side users
                        // of the processor-wide instance mutex.
                        previousInstance = std::move(slot.pluginInstance);
                        previousWasPrepared = slot.pluginPrepared;
                        slot.pluginPrepared = false;

                        const auto identifier = desc.createIdentifierString();
                        if (slot.pendingPluginStateBase64.isNotEmpty()
                            && (slot.pendingPluginStateIdentifier.isEmpty()
                                || slot.pendingPluginStateIdentifier == identifier))
                            pendingStateToApply = slot.pendingPluginStateBase64;

                        slot.pluginInstance = std::move(instance);
                        slot.pluginPrepared = true;
                        slot.hostedPluginName = desc.name;
                        slot.hostedPluginIdentifier = identifier;
                        publishedInstance = slot.pluginInstance.get();
                        ok = true;
                    }
                }

                // Keep the slot-use lock for lifetime safety, but call the VSTi
                // without the processor-wide instance mutex.
                if (publishedInstance != nullptr && pendingStateToApply.isNotEmpty()) {
                    juce::MemoryOutputStream decoded;
                    if (juce::Base64::convertFromBase64(decoded, pendingStateToApply)) {
                        publishedInstance->setStateInformation(
                            decoded.getData(), static_cast<int>(decoded.getDataSize()));
                        // Retain the serialized state as a fallback until a later
                        // non-empty getStateInformation() snapshot replaces it.
                    }
                }
            }
        }

        if (previousInstance != nullptr) {
            if (previousWasPrepared)
                previousInstance->releaseResources();
            previousInstance.reset();
        }

        // If this request became stale, release only if prepareToPlay actually ran.
        // Calling releaseResources on an instance that was never prepared can itself
        // trigger faulty third-party VSTi shutdown paths.
        if (instance != nullptr) {
            if (instancePrepared)
                instance->releaseResources();
            instance.reset();
        }

        if (pluginLoadGeneration[index].load() == generation)
            pluginLoading[index].store(false);

        if (completion && !shuttingDown.load()) {
            juce::MessageManager::callAsync([completion = std::move(completion), ok, errorMessage]() mutable {
                completion(ok, errorMessage);
            });
        }
    });
    return true;
}

bool GalaxyHunterOneProcessor::selectBestProgramForTrack(int trackIndex, const juce::String& instrumentHint,
                                                                          juce::String* selectedProgramName, int* matchScore) {
    if (trackIndex < 0 || trackIndex >= 24) return false;
    const juce::ScopedLock useLock(tracks[static_cast<size_t>(trackIndex)].pluginUseLock);
    const juce::ScopedLock lock(pluginInstanceLock);
    auto* instance = tracks[static_cast<size_t>(trackIndex)].pluginInstance.get();
    if (instance == nullptr) return false;

    // These are the user's explicitly confirmed JADE choices. Every other
    // instrument is matched against the names actually exposed by the loaded JADE instance.
    static constexpr std::pair<const char*, const char*> confirmed[] = {
        {"Synth Bass 1", "Juno Bass 1"},
        {"Synth Bass 2", "Da Juno Bass"},
        {"Lead 1 (square)", "Square Tone"},
        {"Lead 2 (sawtooth)", "After Saw"},
        {"Lead 3 (calliope)", "Caliolead"},
        {"Lead 4 (chiff)", "Wosh Chiff"},
        {"Lead 5 (charang)", "ErHu SynLead"},
        {"Lead 6 (voice)", "OB 2voice Lead"},
        {"Lead 7 (fifths)", "Mega 5ths"},
        {"Lead 8 (bass + lead)", "DBass/Lead"},
        {"Pad 1 (new age)", "AirySpacePad"},
        {"Pad 2 (warm)", "Warm Pad"}
    };

    const auto normalise = [](juce::String value) {
        value = value.toLowerCase();
        value = value.replace("ac.", "acoustic ");
        value = value.replace("e.piano", "electric piano");
        value = value.replace("e. piano", "electric piano");
        value = value.replace("gtr", "guitar");
        value = value.replace("str.", "strings ");
        value = value.replace("str ", "strings ");
        value = value.replace("vox", "voice");
        value = value.replace("sax", "saxophone");
        value = value.replace("brite", "bright");
        value = value.replaceCharacters("_-./\\()[]{}:,;!'+&", "                  ");
        value = value.removeCharacters("0123456789");
        while (value.contains("  ")) value = value.replace("  ", " ");
        return value.trim();
    };
    const auto tokens = [&normalise](const juce::String& value) {
        juce::StringArray result;
        result.addTokens(normalise(value), " ", "");
        result.removeEmptyStrings();
        static const juce::StringArray ignored{"the", "and", "a", "an"};
        for (int i = result.size(); --i >= 0;)
            if (ignored.contains(result[i])) result.remove(i);
        return result;
    };
    const auto scoreNames = [&normalise, &tokens](const juce::String& hint, const juce::String& candidate) {
        const auto a = tokens(hint);
        const auto b = tokens(candidate);
        if (a.isEmpty() || b.isEmpty()) return 0;
        if (normalise(hint) == normalise(candidate)) return 100;

        int common = 0;
        for (const auto& token : a)
            if (b.contains(token)) ++common;

        // A single shared family word (e.g. "Bass") is not a valid match.
        // Require at least two meaningful words unless the complete names match.
        if (common < 2) return 0;
        const int denominator = juce::jmax(a.size(), b.size());
        return juce::jlimit(60, 98, 60 + (common * 38 / juce::jmax(1, denominator)));
    };

    juce::String targetName = instrumentHint.trim();
    for (const auto& item : confirmed) {
        if (instrumentHint.equalsIgnoreCase(item.first)) {
            targetName = item.second;
            break;
        }
    }

    const int programCount = instance->getNumPrograms();
    if (programCount < 1) {
        if (matchScore != nullptr) *matchScore = 0;
        return false;
    }

    int bestProgram = -1;
    int bestScore = 0;
    int secondBestScore = 0;
    juce::String bestName;
    for (int program = 0; program < programCount; ++program) {
        const auto rawName = instance->getProgramName(program).trim();
        if (rawName.isEmpty()) continue;
        const int score = scoreNames(targetName, rawName);
        if (score > bestScore) {
            secondBestScore = bestScore;
            bestScore = score;
            bestProgram = program;
            bestName = rawName;
        } else if (score > secondBestScore) {
            secondBestScore = score;
        }
    }

    if (matchScore != nullptr) *matchScore = bestScore;
    if (selectedProgramName != nullptr) *selectedProgramName = bestName;
    // Refuse ambiguous ties and weak matches instead of loading an unrelated sound.
    if (bestProgram < 0 || bestScore < 75 || (bestScore < 100 && bestScore - secondBestScore < 8))
        return false;

    instance->setCurrentProgram(bestProgram);
    return true;
}


juce::String GalaxyHunterOneProcessor::getProgramInventoryInfoForTrack(int trackIndex) {
    if (trackIndex < 0 || trackIndex >= static_cast<int>(tracks.size()))
        return "Invalid track.";

    const juce::ScopedLock useLock(tracks[static_cast<size_t>(trackIndex)].pluginUseLock);
    const juce::ScopedLock lock(pluginInstanceLock);
    auto* instance = tracks[static_cast<size_t>(trackIndex)].pluginInstance.get();
    if (instance == nullptr)
        return "Track " + juce::String(trackIndex + 1) + ": no instrument loaded.";

    const int count = instance->getNumPrograms();
    const int current = instance->getCurrentProgram();
    juce::String result = "Track " + juce::String(trackIndex + 1)
        + " (" + tracks[static_cast<size_t>(trackIndex)].hostedPluginName + "): "
        + juce::String(count) + " programs exposed by VST interface";

    if (count > 0) {
        const auto currentName = (current >= 0 && current < count)
            ? instance->getProgramName(current).trim() : juce::String("unknown");
        result += "; current #" + juce::String(current) + " = " + currentName;

        const int sampleCount = juce::jmin(4, count);
        result += "; first: ";
        for (int i = 0; i < sampleCount; ++i) {
            if (i > 0) result += " | ";
            result += juce::String(i) + ":" + instance->getProgramName(i).trim();
        }
        if (count > sampleCount) {
            result += "; last: ";
            const int start = juce::jmax(sampleCount, count - 4);
            for (int i = start; i < count; ++i) {
                if (i > start) result += " | ";
                result += juce::String(i) + ":" + instance->getProgramName(i).trim();
            }
        }
    }
    return result;
}

bool GalaxyHunterOneProcessor::selectFirstMatchingProgramForTrack(int trackIndex, const juce::String& instrumentHint) {
    if (trackIndex < 0 || trackIndex >= 24) return false;
    const juce::ScopedLock useLock(tracks[static_cast<size_t>(trackIndex)].pluginUseLock);
    const juce::ScopedLock lock(pluginInstanceLock);
    auto* instance = tracks[static_cast<size_t>(trackIndex)].pluginInstance.get();
    if (instance == nullptr) return false;

    const int programCount = instance->getNumPrograms();
    if (programCount < 1) return false;

    juce::StringArray hintTokens;
    hintTokens.addTokens(instrumentHint.toLowerCase(), " -_/\\()[]{}.,:", "");
    hintTokens.removeEmptyStrings();

    // The final meaningful word usually identifies the instrument family:
    // e.g. "Synth Bass" -> "Bass", "Acoustic Piano" -> "Piano".
    // Try those words from right to left, and for each word choose the first
    // matching program in the synthesizer's own program order.
    for (int tokenIndex = hintTokens.size(); --tokenIndex >= 0;) {
        const auto token = hintTokens[tokenIndex].trim();
        if (token.length() < 3) continue;

        for (int program = 0; program < programCount; ++program) {
            const auto programName = instance->getProgramName(program).trim().toLowerCase();
            if (programName.isEmpty()) continue;

            juce::StringArray programTokens;
            programTokens.addTokens(programName, " -_/\\()[]{}.,:", "");
            programTokens.removeEmptyStrings();
            for (const auto& programToken : programTokens) {
                if (programToken == token) {
                    instance->setCurrentProgram(program);
                    return true;
                }
            }
        }
    }

    return false;
}

bool GalaxyHunterOneProcessor::queueProgramChangeForTrack(int trackIndex, int bankMsb, int bankLsb, int program) {
    if (trackIndex < 0 || trackIndex >= static_cast<int>(tracks.size())
        || program < 0 || program > 127)
        return false;

    const juce::ScopedLock useLock(tracks[static_cast<size_t>(trackIndex)].pluginUseLock);
    const juce::ScopedLock lock(pluginInstanceLock);
    auto& track = tracks[static_cast<size_t>(trackIndex)];
    if (track.pluginInstance == nullptr || !track.hostedPluginName.containsIgnoreCase("Jade"))
        return false;

    track.pendingProgramBankMsb.store(juce::jlimit(0, 127, bankMsb));
    track.pendingProgramBankLsb.store(juce::jlimit(0, 127, bankLsb));
    track.pendingProgramNumber.store(program);
    track.pendingProgramChange.store(true);
    return true;
}


int GalaxyHunterOneProcessor::queueStyleProgramChanges(bool includeBankSelect) {
    int queuedChannels = 0;
    const juce::ScopedLock lock(virtualMidiLock);
    for (int channel = 0; channel < 16; ++channel) {
        const int program = styleParser.channelPrograms[static_cast<size_t>(channel)];
        if (program < 0 || program > 127)
            continue;

        if (includeBankSelect) {
            const int bankMsb = juce::jlimit(0, 127, styleParser.channelBankMsb[static_cast<size_t>(channel)]);
            const int bankLsb = juce::jlimit(0, 127, styleParser.channelBankLsb[static_cast<size_t>(channel)]);
            virtualMidiInput.addEvent(juce::MidiMessage::controllerEvent(channel + 1, 0, bankMsb), 0);
            virtualMidiInput.addEvent(juce::MidiMessage::controllerEvent(channel + 1, 32, bankLsb), 0);
        }
        virtualMidiInput.addEvent(juce::MidiMessage::programChange(channel + 1, program), 0);
        ++queuedChannels;
    }
    return queuedChannels;
}

bool GalaxyHunterOneProcessor::isPluginLoadingForTrack(int trackIndex) const {
    if (trackIndex < 0 || trackIndex >= 24) return false;
    return pluginLoading[static_cast<size_t>(trackIndex)].load();
}

bool GalaxyHunterOneProcessor::unloadPluginInstanceForTrack(int trackIndex) {
    if (trackIndex < 0 || trackIndex >= 24 || shuttingDown.load())
        return false;

    const auto index = static_cast<size_t>(trackIndex);
    // Cancel a pending instantiation as well as preventing it from publishing after unload.
    pluginLoadGeneration[index].fetch_add(1);
    pluginLoading[index].store(false);

    auto& slot = tracks[index];
    const juce::ScopedLock useLock(slot.pluginUseLock);
    juce::AudioPluginInstance* liveInstance = nullptr;
    juce::String savedIdentifier;
    {
        const juce::ScopedLock lock(pluginInstanceLock);
        liveInstance = slot.pluginInstance.get();
        savedIdentifier = slot.hostedPluginIdentifier;
    }
    if (liveInstance == nullptr)
        return false;

    // Preserve the instrument's current patch/state before destroying its live instance.
    // Existing pending state is retained if a plug-in does not provide a state blob.
    try {
        juce::MemoryBlock pluginState;
        liveInstance->getStateInformation(pluginState);
        if (pluginState.getSize() > 0) {
            const auto encodedState = juce::Base64::toBase64(
                pluginState.getData(), pluginState.getSize());
            juce::String stateIdentifier = savedIdentifier;
            if (stateIdentifier.isEmpty())
                stateIdentifier = liveInstance->getPluginDescription().createIdentifierString();

            const juce::ScopedLock lock(pluginInstanceLock);
            if (slot.pluginInstance.get() == liveInstance) {
                slot.pendingPluginStateBase64 = encodedState;
                slot.pendingPluginStateIdentifier = stateIdentifier;
            }
        }
    } catch (...) {
        // A faulty third-party state callback must not prevent the instance from being released.
    }

    std::unique_ptr<juce::AudioPluginInstance> instanceToRelease;
    bool wasPrepared = false;
    {
        const juce::ScopedLock lock(pluginInstanceLock);
        if (slot.pluginInstance.get() != liveInstance)
            return false;
        instanceToRelease = std::move(slot.pluginInstance);
        wasPrepared = slot.pluginPrepared;
        slot.pluginPrepared = false;
        slot.pendingMidi.clear();
        slot.pendingProgramChange.store(false);
        // Keep hostedPluginName, hostedPluginIdentifier, description XML and pending state.
    }

    // This method is called by the message-thread residency manager, never by processBlock.
    // Do not hold the global instance mutex while entering third-party plug-in code.
    if (instanceToRelease != nullptr) {
        if (wasPrepared) {
            try { instanceToRelease->releaseResources(); }
            catch (...) {}
        }
        instanceToRelease.reset();
    }
    return true;
}

bool GalaxyHunterOneProcessor::isPluginLoadedForTrack(int trackIndex) const {
    if (trackIndex < 0 || trackIndex >= 24)
        return false;
    const juce::ScopedLock lock(pluginInstanceLock);
    return tracks[static_cast<size_t>(trackIndex)].pluginInstance != nullptr;
}

int GalaxyHunterOneProcessor::getLoadedHostedPluginCount() const {
    const juce::ScopedLock lock(pluginInstanceLock);
    int count = 0;
    for (const auto& track : tracks)
        if (track.pluginInstance != nullptr)
            ++count;
    return count;
}

int GalaxyHunterOneProcessor::getStoredUnloadedPluginCount() const {
    const juce::ScopedLock lock(pluginInstanceLock);
    int count = 0;
    for (const auto& track : tracks) {
        const bool hasSavedAssignment = track.hostedPluginName.isNotEmpty() && !track.hostedPluginName.equalsIgnoreCase("INT")
            || track.hostedPluginIdentifier.isNotEmpty()
            || track.hostedPluginDescriptionXml.isNotEmpty();
        if (track.pluginInstance == nullptr && hasSavedAssignment)
            ++count;
    }
    return count;
}

void GalaxyHunterOneProcessor::clearPluginForTrack(int trackIndex) {
    if (trackIndex < 0 || trackIndex >= 24) return;
    const auto index = static_cast<size_t>(trackIndex);
    // Clearing an assignment is different from unloading its live instance:
    // invalidate in-flight loads and erase all saved identity/state only on explicit user action.
    pluginLoadGeneration[index].fetch_add(1);
    pluginLoading[index].store(false);

    auto& slot = tracks[index];
    const juce::ScopedLock useLock(slot.pluginUseLock);
    std::unique_ptr<juce::AudioPluginInstance> instanceToRelease;
    bool wasPrepared = false;
    {
        const juce::ScopedLock lock(pluginInstanceLock);
        instanceToRelease = std::move(slot.pluginInstance);
        wasPrepared = slot.pluginPrepared;
        slot.pluginPrepared = false;
        slot.pendingMidi.clear();
        slot.pendingProgramChange.store(false);
        slot.hostedPluginName.clear();
        slot.hostedPluginIdentifier.clear();
        slot.hostedPluginDescriptionXml.clear();
        slot.pendingPluginStateIdentifier.clear();
        slot.pendingPluginStateBase64.clear();
    }

    if (instanceToRelease != nullptr) {
        if (wasPrepared) {
            try { instanceToRelease->releaseResources(); }
            catch (...) {}
        }
        instanceToRelease.reset();
    }
}

void GalaxyHunterOneProcessor::clearAllHostedPlugins() {
    for (int i = 0; i < 24; ++i)
        clearPluginForTrack(i);
}

bool GalaxyHunterOneProcessor::exportRecordedMidi(int trackIndex, const juce::File& destination) {
    if (trackIndex < 0 || trackIndex >= 24) return false;
    const juce::ScopedLock lock(stateLock);
    const auto& seq = tracks[trackIndex].recordedMidi;
    if (seq.getNumEvents() == 0) return false;

    juce::MidiFile midiFile;
    midiFile.setTicksPerQuarterNote(960);
    midiFile.addTrack(seq);
    destination.getParentDirectory().createDirectory();
    juce::FileOutputStream out(destination);
    if (!out.openedOk()) return false;
    return midiFile.writeTo(out);
}

void GalaxyHunterOneProcessor::clearRecordedMidi(int trackIndex) {
    if (trackIndex < 0 || trackIndex >= 24) return;
    const juce::ScopedLock lock(stateLock);
    tracks[trackIndex].recordedMidi.clear();
    tracks[trackIndex].recordedMidiOriginSeconds = -1.0;
}

void GalaxyHunterOneProcessor::resetSectionSelectionToFirstAvailable() {
    const juce::ScopedLock lock(stateLock);
    for (int i = 0; i < kStyleSectionCount; ++i) {
        const auto candidate = static_cast<SectionType>(i);
        if (styleParser.hasSection(candidate)) {
            currentSection = candidate;
            pendingSection = candidate;
            sectionChangePending = false;
            playingFillBeforeNext = false;
            autoFillRotationIndex = 0;
            return;
        }
    }
    autoFillRotationIndex = 0;
    currentSection = SectionType::MainA;
    pendingSection = SectionType::MainA;
    sectionChangePending = false;
    playingFillBeforeNext = false;
}

void GalaxyHunterOneProcessor::requestSection(SectionType next) {
    const juce::ScopedLock lock(stateLock);
    if (!styleParser.hasSection(next)) return;

    const int nextIndex = static_cast<int>(next);
    const bool isMainVariation = nextIndex >= static_cast<int>(SectionType::MainA)
                              && nextIndex <= static_cast<int>(SectionType::MainD);
    const bool isIntro = nextIndex >= static_cast<int>(SectionType::Intro1)
                      && nextIndex <= static_cast<int>(SectionType::Intro3);
    const bool isFill = nextIndex >= static_cast<int>(SectionType::FillA)
                     && nextIndex <= static_cast<int>(SectionType::FillD);
    const bool isBreak = next == SectionType::Break;

    // Selecting VAR 1-4 also stores the destination used after the next INTRO.
    if (isMainVariation)
        preferredMainVariation.store(nextIndex);

    if (!isPlaying.load()) {
        currentSection = next;
        pendingSection = next;
        sectionChangePending = false;
        playingFillBeforeNext = false;
        if (isFill || isBreak) {
            postFillSection = static_cast<SectionType>(preferredMainVariation.load());
            playingFillBeforeNext = true;
            sectionChangePending = true;
        }
        return;
    }

    // VARIATIONS and INTROs are queued directly for the next complete bar.
    // No automatic FILL is inserted when changing variations.
    if (isMainVariation || isIntro) {
        pendingSection = next;
        playingFillBeforeNext = false;
        sectionChangePending = true;
        return;
    }

    if (isFill || isBreak) {
        // FILL IN starts at the current musical phase, not at the next bar.
        // Return to the currently selected MAIN variation when possible.
        const int activeIndex = static_cast<int>(currentSection);
        const bool activeIsMain = activeIndex >= static_cast<int>(SectionType::MainA)
                               && activeIndex <= static_cast<int>(SectionType::MainD);
        const int pendingIndex = static_cast<int>(pendingSection);
        const bool pendingIsMain = pendingIndex >= static_cast<int>(SectionType::MainA)
                                && pendingIndex <= static_cast<int>(SectionType::MainD);
        const auto returnSection = activeIsMain ? currentSection
            : ((playingFillBeforeNext && pendingIsMain) ? pendingSection
                : static_cast<SectionType>(preferredMainVariation.load()));
        postFillSection = returnSection;
        currentSection = next;
        pendingSection = returnSection;
        playingFillBeforeNext = false;
        sectionChangePending = true;
        currentSectionStartBeat = currentBeat;
        return;
    }

    // Endings are one-shot sections; they are also entered on a bar boundary.
    pendingSection = next;
    playingFillBeforeNext = false;
    sectionChangePending = true;
}

void GalaxyHunterOneProcessor::setPlaying(bool play) {
    const bool wasPlaying = isPlaying.exchange(play);
    if (play && !wasPlaying) {
        currentBeat = 0.0;
        currentSectionStartBeat = 0.0;
        clockTickCounter = 0;
    } else if (!play) {
        // Keep the last confirmed chord across ordinary stops. Panic explicitly clears it.
        if (wasPlaying)
            flushStyleNotesRequested.store(true);
        currentBeat = 0.0;
        clockTickCounter = 0;
        for (auto& v : voices) {
            v.active = false;
            v.env = 0.0f;
        }
        for (auto& t : tracks) {
            t.outputLevel.store(0.0f);
            t.pendingMidi.clear();
        }
    }
}

void GalaxyHunterOneProcessor::handleVirtualKeyNote(int midiNote, bool isDown) {
    const juce::ScopedLock lock(virtualMidiLock);
    const int noteIndex = static_cast<size_t>(juce::jlimit(0, 127, midiNote));
    const bool wasSoloKeyDown = livePressedNotes[noteIndex].load();
    const int split = splitPoint.load();
    // If the chord split is moved while a right-hand key is held, still send its NoteOff
    // through the Solo Sounds route snapshot instead of leaving the instrument note hanging.
    if (midiNote < split && (isDown || !wasSoloKeyDown)) {
        const juce::ScopedLock stateGuard(stateLock);
        if (isDown) { leftHandStartRequest.store(true); heldLeftHandNotes.insert(midiNote); }
        else heldLeftHandNotes.erase(midiNote);
        chordUpdatePending = true;
        chordDebounceSamplesRemaining = juce::jmax(1, juce::roundToInt(currentSampleRate * juce::jlimit(5, 100, leftHandReactionMs.load()) / 1000.0));
        return;
    }
    if (isDown) {
        livePressedNotes[noteIndex].store(true);
        lastPressedMidiNote.store(midiNote);
        // Keep original pitch/channel; processBlock fans it out to every overlapping layer.
        virtualMidiInput.addEvent(juce::MidiMessage::noteOn(1, midiNote, 0.8f), 0);
    } else {
        livePressedNotes[noteIndex].store(false);
        virtualMidiInput.addEvent(juce::MidiMessage::noteOff(1, midiNote), 0);
    }
}

void GalaxyHunterOneProcessor::queueStylePreviewNote(int midiChannel, int midiNote, bool isDown) {
    if (stylePlaybackActive.load()) return;
    const int channel = juce::jlimit(1, 16, midiChannel);
    const int trackIndex = 8 + channel - 1;
    const int note = juce::jlimit(0, 127, midiNote);
    const juce::ScopedLock lock(virtualMidiLock);
    const auto message = isDown
        ? juce::MidiMessage::noteOn(channel, note, 0.8f)
        : juce::MidiMessage::noteOff(channel, note);
    stylePreviewMidi[static_cast<size_t>(trackIndex)].addEvent(message, 0);
}

void GalaxyHunterOneProcessor::beginStyleRecording(int midiChannel, int sectionIndex, bool replaceMode, int quantizeId, int countInBars, bool waitForFirstKey) {
    stopStylePlayback();
    styleRecordChannel.store(juce::jlimit(1, 16, midiChannel));
    styleRecordSection.store(juce::jlimit(0, kStyleSectionCount - 1, sectionIndex));
    styleRecordReplaceMode.store(replaceMode);
    styleRecordQuantizeId.store(juce::jlimit(1, 7, quantizeId));
    styleRecordCountInBars.store(juce::jlimit(0, 2, countInBars));
    styleRecordCountInElapsed.store(0.0);
    styleRecordBeat.store(0.0);
    styleRecordRead.store(styleRecordWrite.load());
    // REC starts the metronome immediately. In first-key mode the first MIDI note
    // establishes beat zero and is captured as the first recorded note.
    styleRecordWaitForFirstKey.store(waitForFirstKey);
    const int countIn = waitForFirstKey ? 0 : juce::jlimit(0, 2, countInBars);
    styleRecordCountingIn.store(countIn > 0);
    styleRecordActive.store(countIn == 0 && !waitForFirstKey);
    styleMetronomeEnabled.store(true);
    styleRecordArmed.store(waitForFirstKey && countIn == 0);
}

void GalaxyHunterOneProcessor::stopStyleRecording() {
    styleRecordArmed.store(false);
    styleRecordActive.store(false);
    styleRecordCountingIn.store(false);
    styleRecordWaitForFirstKey.store(false);
}

void GalaxyHunterOneProcessor::startStylePlayback(int midiChannel, int sectionIndex) {
    const int channel = juce::jlimit(1, 16, midiChannel);
    const int trackIndex = 8 + channel - 1;
    stylePlaybackChannel.store(channel);
    stylePlaybackSection.store(juce::jlimit(0, kStyleSectionCount - 1, sectionIndex));
    // Snapshot the pitch offset for the whole audition so NoteOff always matches
    // its NoteOn even if the user changes a transpose control during playback.
    const int auditionTranspose = styleParser.isPercussionChannel(channel) ? 0
        : masterTranspose.load()
            + (automaticOctaveTranspose[static_cast<size_t>(channel - 1)].load()
               + tracks[static_cast<size_t>(trackIndex)].octaveTranspose.load()) * 12;
    stylePlaybackTransposeSemitones.store(auditionTranspose);
    isPlaying.store(false);
    flushStyleNotesRequested.store(true);
    stylePlaybackStopRequested.store(false);
    stylePlaybackStartRequested.store(true);
    stylePlaybackActive.store(true);
}

void GalaxyHunterOneProcessor::stopStylePlayback() {
    if (stylePlaybackActive.exchange(false))
        stylePlaybackStopRequested.store(true);
}

bool GalaxyHunterOneProcessor::popStyleRecordEvent(StyleRecordEvent& event) {
    const auto read = styleRecordRead.load(std::memory_order_relaxed);
    const auto write = styleRecordWrite.load(std::memory_order_acquire);
    if (read == write) return false;
    event = styleRecordQueue[read % styleRecordQueue.size()];
    styleRecordRead.store(read + 1, std::memory_order_release);
    return true;
}

void GalaxyHunterOneProcessor::triggerInternalVoice(int trackIndex, int channel, int note, float velocity, bool noteOn) {
    if (trackIndex < 0 || trackIndex >= 24) return;
    if (noteOn) {
        for (auto& v : voices) {
            if (!v.active) {
                v.active = true;
                v.note = note;
                v.channel = channel;
                v.trackIndex = trackIndex;
                v.phase = 0.0;
                v.velocity = velocity;
                v.env = 1.0f;
                return;
            }
        }
        voices[0].active = true;
        voices[0].note = note;
        voices[0].channel = channel;
        voices[0].trackIndex = trackIndex;
        voices[0].phase = 0.0;
        voices[0].velocity = velocity;
        voices[0].env = 1.0f;
    } else {
        for (auto& v : voices) {
            if (v.active && v.note == note && v.channel == channel && v.trackIndex == trackIndex) {
                v.active = false;
                v.env = 0.0f;
            }
        }
    }
}

void GalaxyHunterOneProcessor::updateCurrentChordLocked() {
    // This function is called only for a non-empty, debounced note set.
    if (heldLeftHandNotes.empty())
        return;

    const auto mode = static_cast<ChordRecognitionMode>(juce::jlimit(0, 1, chordMode.load()));
    if (mode == ChordRecognitionMode::OneFinger) {
        if (oneFingerRootNote < 0 || heldLeftHandNotes.find(oneFingerRootNote) == heldLeftHandNotes.end())
            oneFingerRootNote = *heldLeftHandNotes.begin();

        static constexpr const char* names[12] = {
            "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"
        };
        const int root = ((oneFingerRootNote % 12) + 12) % 12;
        const int bass = ((*heldLeftHandNotes.begin() % 12) + 12) % 12;
        bool minor = false;
        for (const int note : heldLeftHandNotes) {
            if (note != oneFingerRootNote && std::abs(note - oneFingerRootNote) == 3) {
                minor = true;
                break;
            }
        }

        currentChord.valid = true;
        currentChord.root = root;
        currentChord.bass = bass;
        currentChord.quality = minor ? ChordQuality::Minor : ChordQuality::Major;
        currentChord.name = juce::String(names[root]) + (minor ? "m" : "");
        return;
    }

    oneFingerRootNote = -1;
    currentChord = chordDetector.detect(heldLeftHandNotes, ChordRecognitionMode::Chord);
}

void GalaxyHunterOneProcessor::recalculateAutomaticOctaveTransposition() {
    std::array<std::vector<int>, 16> channelNotes;
    for (const auto& section : styleParser.sections) {
        for (const auto& event : section.events) {
            const int channelIndex = juce::jlimit(0, 15, event.midiChannel - 1);
            if (styleParser.isPercussionChannel(event.midiChannel)) continue;
            channelNotes[static_cast<size_t>(channelIndex)].push_back(event.noteNumber);
        }
    }

    auto sortedNotesFor = [&](int channel) {
        auto notes = channelNotes[static_cast<size_t>(channel - 1)];
        std::sort(notes.begin(), notes.end());
        return notes;
    };

    for (int channel = 1; channel <= 16; ++channel) {
        const int index = channel - 1;
        int correction = 0;
        const auto notes = sortedNotesFor(channel);
        if (!notes.empty() && !styleParser.isPercussionChannel(channel)) {
            // CHD1, CHD2 and PAD are aligned per hit against their source voicing.
            if (channel >= 12 && channel <= 14) {
                automaticOctaveTranspose[static_cast<size_t>(index)].store(0);
                continue;
            }

            // Yamaha styles may use channels 2-7 for Intro/Ending material and
            // channels 11-16 for Main/Fill material. Reuse a paired part's role
            // only when patch identity and the actual note-register distributions
            // agree. Events and octave corrections remain separate per channel.
            int roleChannel = channel;
            if (channel >= 2 && channel <= 7) {
                const int pairedChannel = channel + 9;
                const int pairedIndex = pairedChannel - 1;
                const bool samePatch =
                    styleParser.channelPrograms[static_cast<size_t>(index)] >= 0
                    && styleParser.channelPrograms[static_cast<size_t>(index)]
                        == styleParser.channelPrograms[static_cast<size_t>(pairedIndex)]
                    && styleParser.channelBankMsb[static_cast<size_t>(index)]
                        == styleParser.channelBankMsb[static_cast<size_t>(pairedIndex)]
                    && styleParser.channelBankLsb[static_cast<size_t>(index)]
                        == styleParser.channelBankLsb[static_cast<size_t>(pairedIndex)];
                if (samePatch) {
                    const auto pairedNotes = sortedNotesFor(pairedChannel);
                    if (!pairedNotes.empty()) {
                        const int medianA = notes[notes.size() / 2];
                        const int medianB = pairedNotes[pairedNotes.size() / 2];
                        const int lowA = notes[notes.size() / 10];
                        const int highA = notes[(notes.size() * 9) / 10];
                        const int lowB = pairedNotes[pairedNotes.size() / 10];
                        const int highB = pairedNotes[(pairedNotes.size() * 9) / 10];
                        const int overlap = juce::jmax(0, juce::jmin(highA, highB) - juce::jmax(lowA, lowB));
                        const int narrowerSpan = juce::jmax(1, juce::jmin(highA - lowA, highB - lowB));
                        if (std::abs(medianA - medianB) <= 12 && overlap * 2 >= narrowerSpan)
                            roleChannel = pairedChannel;
                    }
                }
            }

            // Yamaha style role ranges: 11=Bass, 12/13=Chord, 14=Pad,
            // 15/16=Phrase. Unknown melodic channels use a conservative range.
            int lowestExpected = 48;
            int highestExpected = 84;
            if (roleChannel == 11) { lowestExpected = 28; highestExpected = 55; }
            else if (roleChannel == 14) { lowestExpected = 45; highestExpected = 76; }
            else if (roleChannel == 15 || roleChannel == 16) { lowestExpected = 52; highestExpected = 88; }

            const int medianNote = notes[notes.size() / 2];
            while (medianNote + correction * 12 < lowestExpected) ++correction;
            while (medianNote + correction * 12 > highestExpected) --correction;
        }
        automaticOctaveTranspose[static_cast<size_t>(index)].store(correction);
    }
}

int GalaxyHunterOneProcessor::transposeNoteSTT(int note, int channel, int trackIndex) {
    if (styleParser.isPercussionChannel(channel)) return note;
    const int idx = juce::jlimit(0, 23, trackIndex);
    const int channelIndex = juce::jlimit(0, 15, channel - 1);

    // Detect the Intro/Ending bass counterpart before applying automatic
    // register correction. Bass register remains anchored to the source style.
    bool isBassPart = (channel == 11);
    if (channel == 2) {
        constexpr size_t introBass = 1;
        constexpr size_t mainBass = 10;
        isBassPart = styleParser.channelPrograms[introBass] >= 0
            && styleParser.channelPrograms[introBass] == styleParser.channelPrograms[mainBass]
            && styleParser.channelBankMsb[introBass] == styleParser.channelBankMsb[mainBass]
            && styleParser.channelBankLsb[introBass] == styleParser.channelBankLsb[mainBass];
    }
    // Automatic octave inference could shift bass by +/-12 semitones on style/plugin restore.
    const int automaticOctaves = isBassPart ? 0
        : automaticOctaveTranspose[static_cast<size_t>(channelIndex)].load();

    int chordShift = 0;
    int chordRootMidi = -1;
    ChordQuality chordQuality = ChordQuality::Major;
    {
        const juce::ScopedLock lock(stateLock);
        if (currentChord.valid) {
            chordShift = currentChord.root;
            chordQuality = currentChord.quality;
            if (chordShift > 6) chordShift -= 12;

            if (isBassPart && !lastConfirmedLeftHandChordNotes.empty()) {
                // Anchor the bass register to the actual root note in the
                // confirmed left-hand voicing, not to the octave stored in
                // the style file. This makes inversions and octave changes
                // in the played chord determine the bass register naturally.
                std::vector<int> voicing(lastConfirmedLeftHandChordNotes.begin(),
                                         lastConfirmedLeftHandChordNotes.end());
                auto middle = voicing.begin()
                    + static_cast<std::ptrdiff_t>(voicing.size() / 2);
                std::nth_element(voicing.begin(), middle, voicing.end());
                const int voicingMiddle = *middle;

                int bestDistance = 128;
                for (const int heldNote : lastConfirmedLeftHandChordNotes) {
                    if (((heldNote % 12) + 12) % 12 != currentChord.root)
                        continue;
                    const int distance = std::abs(heldNote - voicingMiddle);
                    if (distance < bestDistance) {
                        bestDistance = distance;
                        chordRootMidi = heldNote;
                    }
                }

                // If the detected root is not physically present in the
                // voicing, infer its octave from the centre of that voicing.
                if (chordRootMidi < 0) {
                    const int octaveBase = (voicingMiddle / 12) * 12;
                    int bestRootDistance = 128;
                    for (int octaveOffset = -12; octaveOffset <= 12; octaveOffset += 12) {
                        const int candidate = octaveBase + chordShift + octaveOffset;
                        if (candidate < 0 || candidate > 127)
                            continue;
                        const int distance = std::abs(candidate - voicingMiddle);
                        if (distance < bestRootDistance) {
                            bestRootDistance = distance;
                            chordRootMidi = candidate;
                        }
                    }
                }
            }
        }
    }
    const int qualityShift = ChordDetector::qualityAdjustmentForNote(note, chordQuality);
    int64_t chordTransposedNote = static_cast<int64_t>(note) + chordShift + qualityShift;

    if (isBassPart && chordRootMidi >= 0) {
        // Keep each bass-pattern note's chord-relative pitch class, but take
        // its octave from the root's actual position in the played voicing.
        // Explicit global/per-track octave controls are still applied below.
        const int sourceInterval = ((note % 12) + 12) % 12 + qualityShift;
        chordTransposedNote = static_cast<int64_t>(chordRootMidi) + sourceInterval;
    }

    // Global and explicitly selected per-track octave shifts remain effective.
    const int64_t transposedNote = chordTransposedNote + masterTranspose.load()
        + static_cast<int64_t>(automaticOctaves + tracks[idx].octaveTranspose.load()) * 12;
    return static_cast<int>(juce::jlimit<int64_t>(0, 127, transposedNote));
}

void GalaxyHunterOneProcessor::advanceSectionAtBarBoundary() {
    if (!sectionChangePending) return;
    if (playingFillBeforeNext) {
        currentSection = pendingSection;
        pendingSection = postFillSection;
        playingFillBeforeNext = false;
        sectionChangePending = true;
    } else {
        currentSection = pendingSection;
        sectionChangePending = false;
    }
    const double beatsPerBar = juce::jmax(1.0, static_cast<double>(styleParser.timeSigNum) * 4.0 / juce::jmax(1, styleParser.timeSigDen));
    currentSectionStartBeat = std::floor(currentBeat / beatsPerBar) * beatsPerBar;
}

void GalaxyHunterOneProcessor::timerCallback() {
    stopTimer();
    if (shuttingDown.load() || !pluginRestoreRequested.load())
        return;

    if (!audioDevicePrepared.load())
        return;

    // Keep the restore snapshot and all resulting load requests atomic with respect
    // to setStateInformation(). A newer preset must never inherit stale requests.
    const juce::ScopedLock restoreLock(pluginRestoreLock);

    // Resolve every saved instrument slot, not only tracks currently referenced
    // by the active style or enabled Solo layers. A DAW preset must reconstruct
    // the complete saved instrument layout, including currently unused tracks.
    if (isScanningPlugins.load()) {
        startTimer(500);
        return;
    }

    std::vector<std::pair<int, juce::PluginDescription>> restoreRequests;
    int savedInstrumentCount = 0;
    {
        const juce::ScopedLock loadLock(pluginLoadLock);
        for (int trackIndex = 0; trackIndex < static_cast<int>(tracks.size()); ++trackIndex) {
            const auto& slot = tracks[static_cast<size_t>(trackIndex)];
            const juce::ScopedLock useLock(slot.pluginUseLock);
            juce::AudioPluginInstance* existingInstance = nullptr;
            juce::String savedIdentifier;
            juce::String savedPluginName;
            juce::String descriptionXml;
            {
                const juce::ScopedLock instanceLock(pluginInstanceLock);
                existingInstance = slot.pluginInstance.get();
                savedIdentifier = slot.hostedPluginIdentifier;
                savedPluginName = slot.hostedPluginName;
                descriptionXml = slot.hostedPluginDescriptionXml;
            }

            if (savedPluginName.isEmpty()
                || savedPluginName.equalsIgnoreCase("INT")
                || savedIdentifier.isEmpty())
                continue;

            ++savedInstrumentCount;
            if (existingInstance != nullptr
                && existingInstance->getPluginDescription().createIdentifierString() == savedIdentifier)
                continue;

            juce::PluginDescription description;
            bool descriptionFound = false;

            if (descriptionXml.isNotEmpty()) {
                if (auto xml = juce::parseXML(descriptionXml)) {
                    descriptionFound = description.loadFromXml(*xml)
                        && description.isInstrument
                        && description.createIdentifierString() == savedIdentifier;
                }
            }

            if (!descriptionFound) {
                for (const auto& known : knownPlugins.getTypes()) {
                    if (known.isInstrument
                        && known.createIdentifierString() == savedIdentifier) {
                        description = known;
                        descriptionFound = true;
                        break;
                    }
                }
            }

            if (descriptionFound)
                restoreRequests.emplace_back(trackIndex, description);
            else
                juce::Logger::writeToLog(
                    "Galaxy Hunter One: unable to resolve saved VSTi on track "
                    + juce::String(trackIndex + 1) + " (" + savedPluginName
                    + "), identifier: " + savedIdentifier);
        }
    }

    juce::Logger::writeToLog(
        "Galaxy Hunter One: preset VSTi restore — "
        + juce::String(savedInstrumentCount) + " saved instruments; "
        + juce::String(static_cast<int>(restoreRequests.size())) + " queued.");

    pluginRestoreRequested.store(false);

    for (const auto& request : restoreRequests)
        loadPluginForTrack(request.first, request.second);
}

void GalaxyHunterOneProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    currentSampleRate = sampleRate > 0.0 ? sampleRate : 44100.0;
    currentBlockSize = samplesPerBlock > 0 ? samplesPerBlock : 512;
    audioDevicePrepared.store(true);
    if (pluginRestoreRequested.load())
        startTimer(1200);
    for (auto& t : tracks) {
        const juce::ScopedLock useLock(t.pluginUseLock);
        juce::AudioPluginInstance* instance = nullptr;
        bool wasPrepared = false;
        {
            const juce::ScopedLock pointerLock(pluginInstanceLock);
            instance = t.pluginInstance.get();
            wasPrepared = t.pluginPrepared;
            t.pluginPrepared = false;
        }
        if (instance != nullptr) {
            if (wasPrepared)
                instance->releaseResources();
            instance->enableAllBuses();
            instance->setPlayConfigDetails(0, 2, currentSampleRate, currentBlockSize);
            instance->prepareToPlay(currentSampleRate, currentBlockSize);
            const juce::ScopedLock pointerLock(pluginInstanceLock);
            if (t.pluginInstance.get() == instance)
                t.pluginPrepared = true;
        }
    }
}

void GalaxyHunterOneProcessor::releaseResources() {
    audioDevicePrepared.store(false);
    stopTimer();
    for (auto& t : tracks) {
        const juce::ScopedLock useLock(t.pluginUseLock);
        juce::AudioPluginInstance* instance = nullptr;
        {
            const juce::ScopedLock pointerLock(pluginInstanceLock);
            if (t.pluginInstance != nullptr && t.pluginPrepared) {
                instance = t.pluginInstance.get();
                t.pluginPrepared = false;
            }
        }
        if (instance != nullptr)
            instance->releaseResources();
    }
}


juce::File GalaxyHunterOneProcessor::getLicenseStateFile() {
    auto folder = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("UniversalArranger");
    folder.createDirectory();
    return folder.getChildFile("license_state.dat");
}

void GalaxyHunterOneProcessor::loadLicenseState() {
    const auto xml = juce::XmlDocument::parse(getLicenseStateFile());
    if (xml == nullptr || !xml->hasTagName("GalaxyHunterLicense")) {
        licenseValid.store(false);
        return;
    }
    activeLicenseCode = xml->getStringAttribute("active").trim().toUpperCase();
    consumedLicenseCodes.clear();
    if (auto* used = xml->getChildByName("ConsumedCodes"))
        for (auto* item : used->getChildIterator())
            if (item->hasTagName("Code"))
                consumedLicenseCodes.addIfNotAlreadyThere(item->getStringAttribute("value").toUpperCase());
    const bool master = activeLicenseCode == "GH-MASTER-ALWAYS-2026";
    const bool userKey = consumedLicenseCodes.contains(activeLicenseCode);
    licenseValid.store(master || userKey);
}

void GalaxyHunterOneProcessor::saveLicenseState() const {
    juce::XmlElement root("GalaxyHunterLicense");
    root.setAttribute("active", activeLicenseCode);
    auto* used = root.createNewChildElement("ConsumedCodes");
    for (const auto& code : consumedLicenseCodes) {
        auto* item = used->createNewChildElement("Code");
        item->setAttribute("value", code);
    }
    getLicenseStateFile().replaceWithText(root.toString());
}

bool GalaxyHunterOneProcessor::activateLicense(const juce::String& enteredCode) {
    const auto code = enteredCode.trim().toUpperCase();
    if (code == "GH-MASTER-ALWAYS-2026") {
        activeLicenseCode = code;
        licenseValid.store(true);
        saveLicenseState();
        return true;
    }
        if (licenseValid.load() && code == activeLicenseCode)
        return true;

    juce::StringArray validCodes{
        "GH-LVYM-4NJZ-5VN9-P9DE",
        "GH-3LUE-9Z8M-7PUV-N4NM",
        "GH-2DYS-23KB-QJ6X-DWAC",
        "GH-N2XZ-J6MS-4BTP-MDHQ",
        "GH-XMMA-T9LK-8LKD-PSE6",
        "GH-U6EU-SJ9R-SAAW-P7UM",
        "GH-UPPE-MADB-CECH-2Q3L",
        "GH-KGGJ-TPAB-7ZMR-PEZB",
        "GH-GKE3-WLJP-6K48-WWMN",
        "GH-X2ZE-ADLZ-CLHQ-55F7",
        "GH-PXU6-L9YF-7DET-7NJW",
        "GH-NJT5-VCNK-BBRH-RVXZ",
        "GH-PTGR-UY4W-HY2Z-ACRF",
        "GH-BRHZ-YLSH-F9K3-9KEL",
        "GH-W75S-FSTZ-RHT9-52AM",
        "GH-GV3Z-4VSW-9AT4-LL7Q",
        "GH-NF6C-E4TU-84L7-ABN2",
        "GH-KGVZ-GBG4-TS44-AX4G",
        "GH-NJWD-DC4Z-95HH-NMLX",
        "GH-2Z5A-8DWS-MJU5-7NX3",
        "GH-2SNT-4YCZ-GVSC-AG5R",
        "GH-Q236-6BJ2-M5TA-LTBX",
        "GH-QPE3-DEQV-M73Z-4RYT",
        "GH-HHJV-H9N4-TX94-SD6P",
        "GH-MKT5-H47E-K7GW-LTCQ",
        "GH-XWDW-A4WN-N4WU-7ZE9",
        "GH-NPH8-99D3-ED2S-329R",
        "GH-E6UL-5RWG-LM6Y-XP4N",
        "GH-6NV2-THL9-6YJ8-SDH2",
        "GH-URLF-CMTJ-XR22-Q7GD",
        "GH-6M73-9P9P-QPVR-SR9H",
        "GH-YSP6-CVBP-4ZQU-57FY",
        "GH-J8Y3-KCUE-HTTW-4MCF",
        "GH-6FEM-JVEP-3KTV-WS3U",
        "GH-2WDM-EX72-K4FK-HGLW",
        "GH-VFCP-3662-WEAV-6SGT",
        "GH-8D89-DNY9-5M34-MQ63",
        "GH-WHNW-8EKD-6RRT-VCUF",
        "GH-KJZV-RCZP-49ZB-PW3F",
        "GH-223K-X3W6-KYZK-VLRE",
        "GH-PGYF-YFDT-EKET-KGGE",
        "GH-U53P-CL9R-DS7K-VAL5",
        "GH-7C4U-9A5E-E932-LMHE",
        "GH-5YA6-7GDX-B9FV-CP9V",
        "GH-97M2-74E5-5ELX-PQHS",
        "GH-L2UL-RW3R-3ARV-V4RS",
        "GH-4CY8-TN6J-QWK4-ST5N",
        "GH-LGXJ-T6WK-4P5Z-N5X2",
        "GH-977U-8EL5-ZNZW-5DJK",
        "GH-R3PC-EU97-K7KB-XRHW",
        "GH-248E-8BH8-79PD-Y6CQ",
        "GH-DZEL-5HPN-B58P-5A52",
        "GH-ZDXB-LFJM-3DPF-B6LL",
        "GH-3LXK-WX9M-YWNL-5J4B",
        "GH-CVFN-KBVJ-JRZU-89LH",
        "GH-MH9J-VPSB-4UGS-V84N",
        "GH-W8MK-CQCH-KTF4-LC2P",
        "GH-NQE8-8VLS-QBH2-B3MZ",
        "GH-9NFN-8MZ9-VA3L-4TZL",
        "GH-CYVJ-MZVN-BJ7B-9M3F",
        "GH-7XX8-4F8X-C9CA-7EPK",
        "GH-L3G2-NYBA-PCEV-67XH",
        "GH-QR9H-LB8F-S93N-EDV2",
        "GH-Z74T-Z9LY-925B-KG8A",
        "GH-KHPM-4ZK6-HYJF-NFQR",
        "GH-UBM6-KUF4-RC75-6TGQ",
        "GH-L4KR-2KFS-PPMD-3QJZ",
        "GH-GDQL-QZPW-L7US-UMKP",
        "GH-4GRC-BFS4-AZBN-N3XL",
        "GH-FUB7-7HPD-HPJ2-GU8Y",
        "GH-WJTM-YR36-FTVR-J375",
        "GH-E8A2-N63P-LGLT-GE6R",
        "GH-QRHS-W99J-7UMY-HQHR",
        "GH-LVU5-4XKM-FTAJ-MC78",
        "GH-NKDP-SWYQ-UZ6Z-X8VP",
        "GH-AYSA-APCA-7857-RLJT",
        "GH-B6N8-FT22-G9QG-QTZ6",
        "GH-7DFG-HGM8-VK58-2SFG",
        "GH-PR98-ZP84-XJET-QS97",
        "GH-66KC-MGW9-FFUZ-7MLL",
        "GH-DR9K-VAXB-RNH3-6NF8",
        "GH-CWCB-836X-AHKX-G3JP",
        "GH-RPY5-FPB7-7GD6-Z5E3",
        "GH-N2LX-PLRD-V9WU-KRFX",
        "GH-DKD9-QAEP-XEC8-8CEF",
        "GH-U2VK-KHTK-AB8B-3ZRA",
        "GH-99RS-NST7-Y44V-6S2K",
        "GH-Z8NV-MJZL-5HB5-DGXT",
        "GH-BY43-5FBS-6H4L-ZY8W",
        "GH-UE23-APSP-BK69-Q82G",
        "GH-9TWT-DKFW-5PPU-8X2N",
        "GH-KNU7-QA8U-EJ7Y-4KVS",
        "GH-AYPJ-JUJM-8VLH-VEN5",
        "GH-MQS8-X99T-LHD5-EUG6",
        "GH-YDFQ-WWQ5-BBP9-REZA",
        "GH-R3CU-VT88-DPVB-GP9K",
        "GH-ZX8Y-NQU9-S595-7KSZ",
        "GH-KN94-NZTJ-2DPW-GH4W",
        "GH-ZBG4-GQNS-T2CE-GT4F",
        "GH-96BD-JUDB-BPB3-3NGN"
    };
    if (code.isEmpty() || !validCodes.contains(code) || consumedLicenseCodes.contains(code)
        || (activeLicenseCode.isNotEmpty() && activeLicenseCode != code)) {
        activeLicenseCode.clear();
        licenseValid.store(false);
        saveLicenseState();
        return false;
    }
    activeLicenseCode = code;
    consumedLicenseCodes.addIfNotAlreadyThere(code);
    licenseValid.store(true);
    saveLicenseState();
    return true;
}

juce::String GalaxyHunterOneProcessor::getLicenseStatus() const {
    if (!licenseValid.load()) return "LOCKED — ENTER A VALID ACTIVATION CODE";
    return activeLicenseCode == "GH-MASTER-ALWAYS-2026"
        ? "ACTIVE — MASTER CODE" : "ACTIVE — USER LICENSE (THIS COMPUTER)";
}

void GalaxyHunterOneProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();
    if (!licenseValid.load()) { midiMessages.clear(); return; }

    // MIDI-learned shortcuts are consumed at the processor input, so they also
    // work when the DAW (rather than the plug-in editor) owns computer-key focus.
    midiShortcutPassThrough.clear();
    const double inputBpm = juce::jlimit(40.0, 260.0, tempoBPM.load());
    const double inputBeatsPerSample = (inputBpm / 60.0) / juce::jmax(1.0, currentSampleRate);
    for (const auto metadata : midiMessages) {
        const auto message = metadata.getMessage();
        bool consumed = stylePlaybackActive.load();
        if (!consumed && message.isNoteOn()) {
            const int learnAction = midiShortcutLearnAction.exchange(-1);
            if (learnAction >= 0) {
                learnedMidiShortcutNote.store(message.getNoteNumber());
                consumed = true;
            } else {
                const int action = midiShortcutActionByNote[static_cast<size_t>(message.getNoteNumber())].load();
                if (action >= 0) {
                    pendingMidiShortcutAction.store(action);
                    consumed = true;
                }
            }
        } else if (!consumed && message.isNoteOff()) {
            consumed = midiShortcutActionByNote[static_cast<size_t>(message.getNoteNumber())].load() >= 0
                || learnedMidiShortcutNote.load() == message.getNoteNumber();
        }
        if (!consumed
            && (styleRecordArmed.load() || styleRecordActive.load() || styleRecordCountingIn.load())) {
            consumed = true;
            const int monitorChannel = juce::jlimit(1, 16, styleRecordChannel.load());
            const int monitorTrack = 8 + monitorChannel - 1;
            auto monitorMessage = message;
            if (monitorMessage.getChannel() > 0)
                monitorMessage.setChannel(monitorChannel);
            styleRecordMonitorMidi[static_cast<size_t>(monitorTrack)].addEvent(
                monitorMessage, metadata.samplePosition);

            // In FIRST KEY mode, start the take on the first Note On and make that
            // exact MIDI event beat zero. The first note is then recorded normally.
            if (styleRecordArmed.load() && message.isNoteOn()) {
                styleRecordBeat.store(-metadata.samplePosition * inputBeatsPerSample);
                styleRecordActive.store(true);
                styleRecordArmed.store(false);
            }
            if (message.isNoteOnOrOff() && styleRecordActive.load()) {
                    const auto write = styleRecordWrite.load(std::memory_order_relaxed);
                    const auto read = styleRecordRead.load(std::memory_order_acquire);
                    if (write - read < styleRecordQueue.size()) {
                        const bool noteOn = message.isNoteOn();
                        styleRecordQueue[write % styleRecordQueue.size()] = {
                            noteOn ? 1 : 0, message.getNoteNumber(),
                            noteOn ? juce::jlimit(1, 127, (int)message.getVelocity()) : 0,
                            styleRecordBeat.load() + metadata.samplePosition * inputBeatsPerSample
                        };
                        styleRecordWrite.store(write + 1, std::memory_order_release);
                    }
            }
        }
        if (!consumed)
            midiShortcutPassThrough.addEvent(message, metadata.samplePosition);
    }
    midiMessages.clear();
    midiMessages.addEvents(midiShortcutPassThrough, 0, numSamples, 0);

    // Commit a chord only after the complete left-hand note set has remained
    // unchanged for the configured reaction time. The state lock also serializes virtual-key and MIDI input.
    bool confirmedLeftHandRelease = false;
    bool confirmedChordChanged = false;
    std::set<int> confirmedChordNotes;
    {
        const juce::ScopedLock lock(stateLock);
        if (chordUpdatePending) {
            chordDebounceSamplesRemaining -= numSamples;
            if (chordDebounceSamplesRemaining <= 0) {
                chordUpdatePending = false;
                if (heldLeftHandNotes.empty()) {
                    // Preserve the last confirmed chord; an empty key set is not a new chord.
                    confirmedLeftHandRelease = true;
                } else {
                    confirmedChordChanged = (lastConfirmedLeftHandChordNotes != heldLeftHandNotes);
                    updateCurrentChordLocked();
                    lastConfirmedLeftHandChordNotes = heldLeftHandNotes;
                    confirmedChordNotes = lastConfirmedLeftHandChordNotes;
                }
            }
        }
    }

    // Follow the DAW's tempo when the user enables DAW SYNC.
    if (dawSync.load()) {
        if (auto* playHead = getPlayHead()) {
            if (const auto position = playHead->getPosition()) {
                if (const auto hostBpm = position->getBpm()) {
                    if (std::isfinite(*hostBpm) && *hostBpm > 0.0)
                        tempoBPM.store(juce::jlimit(40.0, 260.0, *hostBpm));
                }
            }
        }
    }

    {
        const juce::ScopedLock lock(virtualMidiLock);
        if (!stylePlaybackActive.load())
            midiMessages.addEvents(virtualMidiInput, 0, numSamples, 0);
        virtualMidiInput.clear();
    }

    if (panicRequested.exchange(false)) {
        setPlaying(false);
        midiMessages.clear();
        {
            const juce::ScopedLock lock(stateLock);
            heldLeftHandNotes.clear();
            lastConfirmedLeftHandChordNotes.clear();
            currentChord = DetectedChord{};
            oneFingerRootNote = -1;
            chordUpdatePending = false;
        }
        leftHandStartRequest.store(false);
        lastPressedMidiNote.store(-1);
        for (auto& note : livePressedNotes) note.store(false);
        for (auto& channelRoutes : soloHeldNoteRoutes)
            for (auto& noteRoute : channelRoutes)
                noteRoute.outputNoteByTrack.fill(-1);
        pitchBendValue.store(8192);
        modulationValue.store(0);
        lastSentPitchBend = 8192;
        lastSentModulation = 0;
        // Reset sustain, voices, controllers and pitch on every MIDI channel of every hosted instrument.
        for (auto& track : tracks) {
            for (int channel = 1; channel <= 16; ++channel) {
                track.pendingMidi.addEvent(juce::MidiMessage::controllerEvent(channel, 64, 0), 0);
                track.pendingMidi.addEvent(juce::MidiMessage::controllerEvent(channel, 120, 0), 0);
                track.pendingMidi.addEvent(juce::MidiMessage::controllerEvent(channel, 123, 0), 0);
                track.pendingMidi.addEvent(juce::MidiMessage::controllerEvent(channel, 121, 0), 0);
                track.pendingMidi.addEvent(juce::MidiMessage::pitchWheel(channel, 8192), 0);
            }
        }
    }
    if (flushStyleNotesRequested.exchange(false)) {
        scheduledStyleNoteOffs.clear();
        for (int trackIndex = 8; trackIndex < static_cast<int>(tracks.size()); ++trackIndex) {
            for (int channel = 1; channel <= 16; ++channel) {
                tracks[static_cast<size_t>(trackIndex)].pendingMidi.addEvent(
                    juce::MidiMessage::controllerEvent(channel, 64, 0), 0);
                tracks[static_cast<size_t>(trackIndex)].pendingMidi.addEvent(
                    juce::MidiMessage::controllerEvent(channel, 120, 0), 0);
                tracks[static_cast<size_t>(trackIndex)].pendingMidi.addEvent(
                    juce::MidiMessage::controllerEvent(channel, 123, 0), 0);
            }
        }
    }

    if (stylePlaybackStartRequested.exchange(false)) {
        scheduledStyleNoteOffs.clear();
        for (auto& slot : tracks) {
            slot.pendingMidi.clear();
            for (int channel = 1; channel <= 16; ++channel) {
                slot.pendingMidi.addEvent(juce::MidiMessage::controllerEvent(channel, 120, 0), 0);
                slot.pendingMidi.addEvent(juce::MidiMessage::controllerEvent(channel, 123, 0), 0);
            }
        }
        for (auto& voice : voices) { voice.active = false; voice.env = 0.0f; }
        {
            const juce::ScopedLock lock(virtualMidiLock);
            virtualMidiInput.clear();
            for (auto& preview : stylePreviewMidi) preview.clear();
        }
        stylePlaybackBeat = -1.0e-9;
    }
    if (stylePlaybackStopRequested.exchange(false)) {
        scheduledStyleNoteOffs.clear();
        for (auto& slot : tracks) {
            slot.pendingMidi.clear();
            for (int channel = 1; channel <= 16; ++channel)
                slot.pendingMidi.addEvent(juce::MidiMessage::controllerEvent(channel, 123, 0), 0);
        }
    }

    // A confirmed chord change immediately replaces only the active notes from
    // CHD1/CHD2/PAD. Independent bass, phrase, rhythm and percussion notes keep
    // their original scheduled NoteOffs and are left untouched.
    if (confirmedChordChanged) {
        std::vector<ScheduledStyleNoteOff> activeChordGroups;
        std::set<std::uint64_t> seenGroups;
        for (const auto& activeNote : scheduledStyleNoteOffs) {
            if (activeNote.channel < 12 || activeNote.channel > 14
                || activeNote.trackIndex < 0
                || activeNote.trackIndex >= static_cast<int>(tracks.size()))
                continue;

            tracks[static_cast<size_t>(activeNote.trackIndex)].pendingMidi.addEvent(
                juce::MidiMessage::noteOff(activeNote.channel, activeNote.note), 0);
            if (activeNote.groupId != 0 && seenGroups.insert(activeNote.groupId).second)
                activeChordGroups.push_back(activeNote);
        }

        scheduledStyleNoteOffs.erase(
            std::remove_if(scheduledStyleNoteOffs.begin(), scheduledStyleNoteOffs.end(),
                [](const ScheduledStyleNoteOff& note) {
                    return note.channel >= 12 && note.channel <= 14;
                }),
            scheduledStyleNoteOffs.end());

        // Revoice every still-sounding chord hit immediately, keeping its
        // original rhythmic end time, velocity and register alignment.
        if (isPlaying.load() && !confirmedChordNotes.empty()) {
            for (const auto& group : activeChordGroups) {
                if (group.trackIndex < 0 || group.trackIndex >= static_cast<int>(tracks.size()))
                    continue;
                std::vector<int> heldNotes(confirmedChordNotes.begin(), confirmedChordNotes.end());
                const auto heldMiddle = heldNotes.begin()
                    + static_cast<std::ptrdiff_t>(heldNotes.size() / 2);
                std::nth_element(heldNotes.begin(), heldMiddle, heldNotes.end());
                const int hitOctaveCorrection = juce::roundToInt(
                    static_cast<double>(group.sourceRegister - *heldMiddle) / 12.0);
                const int channelIndex = juce::jlimit(0, 15, group.channel - 1);
                const int automaticOctaves = automaticOctaveTranspose[static_cast<size_t>(channelIndex)].load();
                const int octaveShift = (hitOctaveCorrection + automaticOctaves
                    + tracks[static_cast<size_t>(group.trackIndex)].octaveTranspose.load()) * 12;
                const int globalShift = masterTranspose.load() + octaveShift;
                std::set<int> replacementNotes;
                for (const int heldNote : confirmedChordNotes)
                    replacementNotes.insert(juce::jlimit(0, 127, heldNote + globalShift));

                for (const int note : replacementNotes) {
                    tracks[static_cast<size_t>(group.trackIndex)].pendingMidi.addEvent(
                        juce::MidiMessage::noteOn(group.channel, note,
                            static_cast<juce::uint8>(juce::jlimit(1, 127, group.velocity))), 0);
                    scheduledStyleNoteOffs.push_back({
                        group.beat, group.trackIndex, group.channel, note,
                        group.velocity, group.sourceRegister, group.groupId
                    });
                }
            }
        }
    }

    const int split = splitPoint.load();
    bool chordChanged = false;
    bool leftHandNoteOn = stylePlaybackActive.load() ? false : leftHandStartRequest.exchange(false);
    if (stylePlaybackActive.load()) leftHandStartRequest.store(false);
    {
        const juce::ScopedLock lock(stateLock);
        for (const auto metadata : midiMessages) {
            const auto msg = metadata.getMessage();
            if (msg.isNoteOn() && msg.getVelocity() > 0) {
                if (msg.getNoteNumber() < split) {
                    leftHandNoteOn = true;
                    heldLeftHandNotes.insert(msg.getNoteNumber());
                    chordChanged = true;
                }
            } else if (msg.isNoteOff() || (msg.isNoteOn() && msg.getVelocity() == 0)) {
                if (msg.getNoteNumber() < split) {
                    heldLeftHandNotes.erase(msg.getNoteNumber());
                    chordChanged = true;
                }
            }
        }
        if (chordChanged) {
            chordUpdatePending = true;
            chordDebounceSamplesRemaining = juce::jmax(1, juce::roundToInt(currentSampleRate * juce::jlimit(5, 100, leftHandReactionMs.load()) / 1000.0));
            // A new or changing chord invalidates a release decision from an earlier block.
            confirmedLeftHandRelease = false;
        }
    }

    const auto startMode = static_cast<ArrangerStartMode>(arrangerStartMode.load());
    if (!stylePlaybackActive.load() &&
        (startMode == ArrangerStartMode::SyncStart ||
         startMode == ArrangerStartMode::PlayUntilStop) && leftHandNoteOn) {
        // Both keyboard-triggered modes start on the first left-hand note.
        if (!isPlaying.load())
            setPlaying(true);
    }

    if (startMode == ArrangerStartMode::SyncStart && confirmedLeftHandRelease) {
        const juce::ScopedLock lock(stateLock);
        if (heldLeftHandNotes.empty() && !chordUpdatePending)
            setPlaying(false);
    }

    bool anySolo = false;
    for (const auto& t : tracks) {
        if (t.solo.load()) { anySolo = true; break; }
    }

    const double bpm = juce::jlimit(40.0, 260.0, tempoBPM.load());
    const double beatsPerSample = (bpm / 60.0) / currentSampleRate;
    const double blockSeconds = static_cast<double>(numSamples) / currentSampleRate;
    bool stopAfterThisBlock = false;

    if (isPlaying.load() && !stylePlaybackActive.load()) {
        const double beatsPerBar = juce::jmax(1.0, static_cast<double>(styleParser.timeSigNum) * 4.0 / juce::jmax(1, styleParser.timeSigDen));
        const double prevBeat = currentBeat;
        const double deltaBeats = juce::jmax(0.0, beatsPerSample * numSamples);
        currentBeat += deltaBeats;

        const int prevBar = static_cast<int>(std::floor(prevBeat / beatsPerBar));
        const int currBar = static_cast<int>(std::floor(currentBeat / beatsPerBar));
        if (currBar > prevBar)
            advanceSectionAtBarBoundary();

        const auto& sec = styleParser.sections[static_cast<size_t>(currentSection)];
        int effectiveBars = juce::jmax(1, sec.lengthBars);
        for (const int bars : sec.trackLoopBars)
            effectiveBars = juce::jmax(effectiveBars, bars);
        const double loopBeats = static_cast<double>(effectiveBars) * beatsPerBar;

        auto queueDueStyleNoteOffs = [&](double throughBeat) {
            auto it = scheduledStyleNoteOffs.begin();
            while (it != scheduledStyleNoteOffs.end()) {
                if (it->beat <= throughBeat + 1.0e-9) {
                    const int sampleOffset = juce::jlimit(0, juce::jmax(0, numSamples - 1),
                        static_cast<int>((it->beat - prevBeat) / juce::jmax(1.0e-9, beatsPerSample)));
                    tracks[static_cast<size_t>(it->trackIndex)].pendingMidi.addEvent(
                        juce::MidiMessage::noteOff(it->channel, it->note), sampleOffset);
                    it = scheduledStyleNoteOffs.erase(it);
                } else {
                    ++it;
                }
            }
        };
        queueDueStyleNoteOffs(prevBeat);

        auto dispatchSlice = [&](double sliceStart, double sliceEnd, double sliceOffsetBeats) {
            if (sliceEnd <= sliceStart) return;
            for (const auto& ev : sec.events) {
                if ((styleRecordArmed.load() || styleRecordActive.load() || styleRecordCountingIn.load())
                    && ev.midiChannel == styleRecordChannel.load())
                    continue;
                const int styleChannel = juce::jlimit(0, 15, ev.midiChannel - 1);
                const int trk = 8 + styleChannel;
                const int channelBars = sec.trackLoopBars[static_cast<size_t>(styleChannel)] > 0
                    ? sec.trackLoopBars[static_cast<size_t>(styleChannel)]
                    : juce::jmax(1, sec.lengthBars);
                const double trackLoopBeats = static_cast<double>(channelBars) * beatsPerBar;
                const double rawEventBeat = std::fmod(ev.beatOffset, trackLoopBeats);
                const double eventPhase = rawEventBeat < 0.0 ? rawEventBeat + trackLoopBeats : rawEventBeat;
                const bool isChordPart = ev.midiChannel >= 12 && ev.midiChannel <= 14;

                // Emit every repetition that falls inside this section slice.
                for (double normEv = eventPhase; normEv < sliceEnd - 1.0e-10; normEv += trackLoopBeats) {
                    if (normEv < sliceStart - 1.0e-10)
                        continue;

                // CHD1, CHD2 and PAD store chord rhythm, not the chord voicing.
                // Treat simultaneous notes on one chord channel as one rhythmic hit.
                if (isChordPart) {
                    bool alreadyHandled = false;
                    double hitDuration = juce::jmax(0.05, ev.durationBeats);
                    int hitVelocity = ev.velocity;
                    for (const auto& other : sec.events) {
                        if (other.midiChannel != ev.midiChannel)
                            continue;
                        const double otherBeatRaw = std::fmod(other.beatOffset, trackLoopBeats);
                        const double otherBeat = otherBeatRaw < 0.0 ? otherBeatRaw + trackLoopBeats : otherBeatRaw;
                        if (std::abs(otherBeat - eventPhase) > 1.0e-8)
                            continue;
                        if (&other != &ev && &other < &ev)
                            alreadyHandled = true;
                        hitDuration = juce::jmax(hitDuration, other.durationBeats);
                        hitVelocity = juce::jmax(hitVelocity, other.velocity);
                    }
                    if (alreadyHandled)
                        continue;

                    const double offsetBeats = sliceOffsetBeats + (normEv - sliceStart);
                    const double eventBeat = prevBeat + offsetBeats;
                    queueDueStyleNoteOffs(eventBeat);
                    const int sampleOffset = juce::jlimit(0, juce::jmax(0, numSamples - 1),
                        static_cast<int>(offsetBeats / juce::jmax(1.0e-9, beatsPerSample)));
                    const auto velByte = static_cast<juce::uint8>(juce::jlimit(1, 127, hitVelocity));

                    std::set<int> chordNotes;
                    {
                        const juce::ScopedLock lock(stateLock);
                        chordNotes = lastConfirmedLeftHandChordNotes;
                    }

                    // Determine the source register for this rhythmic hit even
                    // before a left-hand chord has first been confirmed.
                    std::vector<int> sourceHitNotes;
                    for (const auto& sourceEvent : sec.events) {
                        if (sourceEvent.midiChannel != ev.midiChannel) continue;
                        const double sourceBeatRaw = std::fmod(sourceEvent.beatOffset, trackLoopBeats);
                        const double sourceBeat = sourceBeatRaw < 0.0 ? sourceBeatRaw + trackLoopBeats : sourceBeatRaw;
                        if (std::abs(sourceBeat - eventPhase) <= 1.0e-8)
                            sourceHitNotes.push_back(sourceEvent.noteNumber);
                    }
                    int sourceRegister = ev.noteNumber;
                    if (!sourceHitNotes.empty()) {
                        const auto sourceMiddle = sourceHitNotes.begin()
                            + static_cast<std::ptrdiff_t>(sourceHitNotes.size() / 2);
                        std::nth_element(sourceHitNotes.begin(), sourceMiddle, sourceHitNotes.end());
                        sourceRegister = *sourceMiddle;
                    }

                    // Use the last complete, debounced chord after key release in all Start Modes.
                    // The single-note fallback is only for playback before any chord has been confirmed.
                    if (chordNotes.empty()) {
                        chordNotes.insert(transposeNoteSTT(ev.noteNumber, ev.midiChannel, trk));
                    } else {
                        // Match the generated left-hand chord register to the actual
                        // source-note register of this CHD/PAD hit. This is recalculated
                        // per hit so changing chord inversions does not cause octave jumps.
                        std::vector<int> heldNotes(chordNotes.begin(), chordNotes.end());
                        const auto heldMiddle = heldNotes.begin()
                            + static_cast<std::ptrdiff_t>(heldNotes.size() / 2);
                        std::nth_element(heldNotes.begin(), heldMiddle, heldNotes.end());
                        const int hitOctaveCorrection = juce::roundToInt(
                            static_cast<double>(sourceRegister - *heldMiddle) / 12.0);
                        const int automaticOctaves = automaticOctaveTranspose[static_cast<size_t>(styleChannel)].load();
                        const int octaveShift = (hitOctaveCorrection + automaticOctaves
                            + tracks[static_cast<size_t>(trk)].octaveTranspose.load()) * 12;
                        const int globalShift = masterTranspose.load() + octaveShift;
                        std::set<int> transposedNotes;
                        for (const int heldNote : chordNotes)
                            transposedNotes.insert(juce::jlimit(0, 127, heldNote + globalShift));
                        chordNotes.swap(transposedNotes);
                    }

                    const std::uint64_t chordGroupId = nextScheduledStyleGroupId++;
                    for (const int note : chordNotes) {
                        // Retire any older scheduled off for this exact note before retriggering it.
                        // This prevents an earlier hit's delayed NoteOff from cutting off this hit.
                        auto oldOff = scheduledStyleNoteOffs.begin();
                        while (oldOff != scheduledStyleNoteOffs.end()) {
                            if (oldOff->trackIndex == trk && oldOff->channel == ev.midiChannel
                                && oldOff->note == note) {
                                oldOff = scheduledStyleNoteOffs.erase(oldOff);
                            } else {
                                ++oldOff;
                            }
                        }
                        tracks[static_cast<size_t>(trk)].pendingMidi.addEvent(
                            juce::MidiMessage::noteOff(ev.midiChannel, note), sampleOffset);
                        tracks[static_cast<size_t>(trk)].pendingMidi.addEvent(
                            juce::MidiMessage::noteOn(ev.midiChannel, note, velByte), sampleOffset);
                        scheduledStyleNoteOffs.push_back({
                            eventBeat + hitDuration, trk, ev.midiChannel, note,
                            hitVelocity, sourceRegister, chordGroupId
                        });
                    }
                    continue;
                }

                // Bass, phrase and rhythm tracks retain their original per-note behaviour.
                const int note = transposeNoteSTT(ev.noteNumber, ev.midiChannel, trk);
                const double offsetBeats = sliceOffsetBeats + (normEv - sliceStart);
                const double eventBeat = prevBeat + offsetBeats;
                queueDueStyleNoteOffs(eventBeat);
                const int sampleOffset = juce::jlimit(0, juce::jmax(0, numSamples - 1),
                    static_cast<int>(offsetBeats / juce::jmax(1.0e-9, beatsPerSample)));

                tracks[static_cast<size_t>(trk)].pendingMidi.addEvent(
                    juce::MidiMessage::noteOff(ev.midiChannel, note), sampleOffset);
                const auto velByte = static_cast<juce::uint8>(juce::jlimit(1, 127, ev.velocity));
                tracks[static_cast<size_t>(trk)].pendingMidi.addEvent(
                    juce::MidiMessage::noteOn(ev.midiChannel, note, velByte), sampleOffset);
                scheduledStyleNoteOffs.push_back({
                    eventBeat + juce::jmax(0.05, ev.durationBeats), trk, ev.midiChannel, note
                });
                }
            }
        };

        double pos = prevBeat;
        double remaining = deltaBeats;
        double accOffset = 0.0;
        while (remaining > 0.0) {
            // Every section owns its own loop origin. Using the transport's absolute
            // beat here shifts a section's first pattern when it starts after a
            // non-matching number of bars (for example a 3-bar loop after bar 4).
            const double sectionPosition = juce::jmax(0.0, pos - currentSectionStartBeat);
            const double modPos = std::fmod(sectionPosition, loopBeats);
            const double curInLoop = modPos < 0.0 ? (modPos + loopBeats) : modPos;
            const double toWrap = loopBeats - curInLoop;
            const double step = juce::jmin(remaining, toWrap);
            dispatchSlice(curInLoop, curInLoop + step, accOffset);
            pos += step;
            remaining -= step;
            accOffset += step;
        }
        queueDueStyleNoteOffs(currentBeat);

        // INTRO sections play once and then enter the previously selected MAIN variation.
        const int sectionIndex = static_cast<int>(currentSection);
        const bool isIntro = sectionIndex >= static_cast<int>(SectionType::Intro1)
                          && sectionIndex <= static_cast<int>(SectionType::Intro3);
        const bool isEnding = sectionIndex >= static_cast<int>(SectionType::Outro1)
                           && sectionIndex <= static_cast<int>(SectionType::Outro4);
        if (isIntro && (currentBeat - currentSectionStartBeat) >= loopBeats) {
            auto mainSection = static_cast<SectionType>(preferredMainVariation.load());
            if (!styleParser.hasSection(mainSection)) {
                mainSection = SectionType::MainA;
                for (int i = 0; i < 4; ++i) {
                    const auto candidate = static_cast<SectionType>(static_cast<int>(SectionType::MainA) + i);
                    if (styleParser.hasSection(candidate)) { mainSection = candidate; break; }
                }
            }
            currentSection = mainSection;
            currentSectionStartBeat = currentBeat;
        }
        // ENDING sections are one-shot; stop after their final audio block has rendered.
        if (isEnding && (currentBeat - currentSectionStartBeat) >= loopBeats)
            stopAfterThisBlock = true;
    }

    // Isolated Style Editor audition: loop only the selected channel in the selected section.
    // Notes go straight to the matching hosted VSTi slot, without arranger chord,
    // transpose, section-transition, or accompaniment processing.
    if (stylePlaybackActive.load()) {
        const int channel = juce::jlimit(1, 16, stylePlaybackChannel.load());
        const int trackIndex = 8 + channel - 1;
        const int sectionIndex = juce::jlimit(0, kStyleSectionCount - 1, stylePlaybackSection.load());
        const auto& section = styleParser.sections[static_cast<size_t>(sectionIndex)];
        const double beatsPerBar = juce::jmax(1.0,
            static_cast<double>(styleParser.timeSigNum) * 4.0 / juce::jmax(1, styleParser.timeSigDen));
        // Style Editor audition follows the full section length. A shorter
        // per-track arranger loop must not truncate a section explicitly extended
        // by the user in the Recorder.
        const int auditionLoopBars = juce::jmax(1, section.lengthBars);
        const double loopBeats = juce::jmax(1.0, static_cast<double>(auditionLoopBars) * beatsPerBar);
        const double previousBeat = stylePlaybackBeat;
        const double nextBeat = previousBeat + beatsPerSample * numSamples;
        auto queueBoundary = [&](double phase, const StyleEvent& event, bool noteOn) {
            const auto firstLoop = static_cast<long long>(std::floor((previousBeat - phase) / loopBeats)) - 1;
            const auto lastLoop = static_cast<long long>(std::floor((nextBeat - phase) / loopBeats)) + 1;
            for (auto loop = firstLoop; loop <= lastLoop; ++loop) {
                const double absoluteBeat = phase + static_cast<double>(loop) * loopBeats;
                if (absoluteBeat <= previousBeat + 1.0e-10 || absoluteBeat > nextBeat + 1.0e-10)
                    continue;
                const int sampleOffset = juce::jlimit(0, juce::jmax(0, numSamples - 1),
                    juce::roundToInt((absoluteBeat - previousBeat) / juce::jmax(1.0e-12, beatsPerSample)));
                // Match the arranger's global, automatic-register and manual
                // track-octave offsets while keeping Style Editor audition isolated
                // from chord-following and accompaniment processing.
                const int previewNote = juce::jlimit(0, 127,
                    event.noteNumber + stylePlaybackTransposeSemitones.load());
                const auto message = noteOn
                    ? juce::MidiMessage::noteOn(channel, previewNote,
                        static_cast<juce::uint8>(juce::jlimit(1, 127, event.velocity)))
                    : juce::MidiMessage::noteOff(channel, previewNote);
                tracks[static_cast<size_t>(trackIndex)].pendingMidi.addEvent(message, sampleOffset);
            }
        };
        if (section.present) {
            for (const auto& event : section.events) {
                if (event.midiChannel != channel || event.noteNumber < 0 || event.noteNumber > 127)
                    continue;
                const double rawBeat = std::fmod(event.beatOffset, loopBeats);
                const double startPhase = rawBeat < 0.0 ? rawBeat + loopBeats : rawBeat;
                const double duration = juce::jmax(0.0625, event.durationBeats);
                queueBoundary(startPhase, event, true);
                queueBoundary(startPhase + duration, event, false);
            }
        }
        stylePlaybackBeat = nextBeat;
    }

    // Three independently overlapping Solo Sounds ranges fan out to up to two VSTi slots each.
    const int layerChordSplit = splitPoint.load();
    juce::MidiBuffer soloMidiByTrack[8];
    const int zoneTrack[3] = {
        juce::jlimit(0, 7, soloZoneTrack[0].load()),
        juce::jlimit(0, 7, soloZoneTrack[1].load()),
        juce::jlimit(0, 7, soloZoneTrack[2].load())
    };
    const int zoneSecondaryTrack[3] = {
        juce::jlimit(0, 7, soloZoneSecondaryTrack[0].load()),
        juce::jlimit(0, 7, soloZoneSecondaryTrack[1].load()),
        juce::jlimit(0, 7, soloZoneSecondaryTrack[2].load())
    };
    std::array<int, 8> soloGroupMasterTrack{{ -1, -1, -1, -1, -1, -1, -1, -1 }};
    for (int layer = 0; layer < 3; ++layer) {
        const int primary = zoneTrack[layer];
        const int secondary = zoneSecondaryTrack[layer];
        if (secondary != primary)
            soloGroupMasterTrack[static_cast<size_t>(secondary)] = primary;
    }
    for (const auto metadata : midiMessages) {
        auto msg = metadata.getMessage();
        const int pos = metadata.samplePosition;
        if (msg.isNoteOnOrOff()) {
            const int n = juce::jlimit(0, 127, msg.getNoteNumber());
            const int sourceChannel = juce::jlimit(1, 16, msg.getChannel()) - 1;
            const bool isOn = msg.isNoteOn() && msg.getVelocity() > 0;
            livePressedNotes[static_cast<size_t>(n)].store(isOn);
            if (isOn) lastPressedMidiNote.store(n);
            auto& route = soloHeldNoteRoutes[static_cast<size_t>(sourceChannel)][static_cast<size_t>(n)];
            if (isOn) {
                for (int track = 0; track < 8; ++track) {
                    const int previousNote = route.outputNoteByTrack[static_cast<size_t>(track)];
                    if (previousNote >= 0) soloMidiByTrack[track].addEvent(juce::MidiMessage::noteOff(track + 1, previousNote), pos);
                    route.outputNoteByTrack[static_cast<size_t>(track)] = -1;
                }
                if (n < layerChordSplit) continue;
                for (int layer = 0; layer < 3; ++layer) {
                    if (!soloLayerEnabled[static_cast<size_t>(layer)].load()) continue;
                    const int low = juce::jlimit(layerChordSplit, 108, soloLayerLow[static_cast<size_t>(layer)].load());
                    const int high = juce::jlimit(low, 108, soloLayerHigh[static_cast<size_t>(layer)].load());
                    if (n < low || n > high) continue;
                    const int primaryTrack = zoneTrack[layer];
                    const int secondaryTrack = zoneSecondaryTrack[layer];
                    const int transpose = masterTranspose.load() + tracks[static_cast<size_t>(primaryTrack)].octaveTranspose.load() * 12;
                    const int outputNote = juce::jlimit(0, 127, n + transpose);
                    const int targets[2] = { primaryTrack, secondaryTrack };
                    for (int s = 0; s < 2; ++s) {
                        const int targetTrack = targets[s];
                        if (s == 1 && targetTrack == primaryTrack) continue;
                        if (route.outputNoteByTrack[static_cast<size_t>(targetTrack)] >= 0) continue;
                        route.outputNoteByTrack[static_cast<size_t>(targetTrack)] = outputNote;
                        auto forwarded = msg;
                        forwarded.setNoteNumber(outputNote);
                        forwarded.setChannel(targetTrack + 1);
                        soloMidiByTrack[targetTrack].addEvent(forwarded, pos);
                    }
                }
            } else {
                // NoteOff follows the stored NoteOn destinations even after ranges/slots move.
                for (int track = 0; track < 8; ++track) {
                    const int outputNote = route.outputNoteByTrack[static_cast<size_t>(track)];
                    if (outputNote < 0) continue;
                    soloMidiByTrack[track].addEvent(juce::MidiMessage::noteOff(track + 1, outputNote), pos);
                    route.outputNoteByTrack[static_cast<size_t>(track)] = -1;
                }
            }
        } else {
            if (msg.isPitchWheel()) {
                pitchBendValue.store(juce::jlimit(0, 16383, msg.getPitchWheelValue()));
                lastSentPitchBend = juce::jlimit(0, 16383, msg.getPitchWheelValue());
            }
            if (msg.isController() && msg.getControllerNumber() == 1)
                modulationValue.store(juce::jlimit(0, 127, msg.getControllerValue()));
            bool forwardedTracks[8]{};
            for (int layer = 0; layer < 3; ++layer) {
                if (!soloLayerEnabled[static_cast<size_t>(layer)].load()) continue;
                const int targets[2] = { zoneTrack[layer], zoneSecondaryTrack[layer] };
                for (int targetTrack : targets) {
                    if (forwardedTracks[targetTrack]) continue;
                    forwardedTracks[targetTrack] = true;
                    auto forwarded = msg;
                    if (forwarded.isPitchWheel()) forwarded.setChannel(targetTrack + 1);
                    soloMidiByTrack[targetTrack].addEvent(forwarded, pos);
                }
            }
        }
    }
    const int currentPitchBend = juce::jlimit(0, 16383, pitchBendValue.load());
    const int currentModulation = juce::jlimit(0, 127, modulationValue.load());
    if (currentPitchBend != lastSentPitchBend || currentModulation != lastSentModulation) {
        bool sentTracks[8]{};
        for (int layer = 0; layer < 3; ++layer) {
            if (!soloLayerEnabled[static_cast<size_t>(layer)].load()) continue;
            const int targets[2] = { zoneTrack[layer], zoneSecondaryTrack[layer] };
            for (int targetTrack : targets) {
                if (sentTracks[targetTrack]) continue;
                sentTracks[targetTrack] = true;
                const int channel = targetTrack + 1;
                if (currentPitchBend != lastSentPitchBend)
                    soloMidiByTrack[targetTrack].addEvent(juce::MidiMessage::pitchWheel(channel, currentPitchBend), 0);
                if (currentModulation != lastSentModulation)
                    soloMidiByTrack[targetTrack].addEvent(juce::MidiMessage::controllerEvent(channel, 1, currentModulation), 0);
            }
        }
        lastSentPitchBend = currentPitchBend;
        lastSentModulation = currentModulation;
    }

    // Record armed live MIDI (including 3 solo tracks: 16=Main, 17=Instrument 2, 18=Instrument 3)
    const int liveIdx = juce::jlimit(0, 23, liveInputTrack.load());
    auto recordIntoTrack = [&](int trkIdx, const juce::MidiBuffer& srcBuf) {
        if (!tracks[trkIdx].recordArmed.load()) return;
        const juce::ScopedLock lock(stateLock);
        if (tracks[trkIdx].recordedMidiOriginSeconds < 0.0)
            tracks[trkIdx].recordedMidiOriginSeconds = recordingTimeSeconds;
        for (const auto metadata : srcBuf) {
            auto msg = metadata.getMessage();
            if (msg.isNoteOnOrOff()) {
                const double t = (recordingTimeSeconds - tracks[trkIdx].recordedMidiOriginSeconds)
                                 + (static_cast<double>(metadata.samplePosition) / currentSampleRate);
                msg.setTimeStamp(t);
                tracks[trkIdx].recordedMidi.addEvent(msg);
            }
        }
    };
    recordIntoTrack(liveIdx, midiMessages);
    for (int soloTrack = 0; soloTrack < 8; ++soloTrack)
        if (soloTrack != liveIdx)
            recordIntoTrack(soloTrack, soloMidiByTrack[soloTrack]);
    recordingTimeSeconds += blockSeconds;

    // Render internal synth voices & hosted plugins
    juce::AudioBuffer<float> trackBuf(2, numSamples);
    for (int i = 0; i < 24; ++i) {
        trackBuf.clear();
        juce::MidiBuffer stylePreviewForTrack;
        {
            const juce::ScopedLock previewLock(virtualMidiLock);
            stylePreviewForTrack.addEvents(stylePreviewMidi[static_cast<size_t>(i)], 0, numSamples, 0);
            stylePreviewMidi[static_cast<size_t>(i)].clear();
        }
        const int auditionTrack = 8 + juce::jlimit(1, 16, stylePlaybackChannel.load()) - 1;
        const bool auditioning = stylePlaybackActive.load();
        const int controlTrack = (i < 8 && soloGroupMasterTrack[static_cast<size_t>(i)] >= 0)
            ? soloGroupMasterTrack[static_cast<size_t>(i)] : i;
        const bool audible = auditioning ? (i == auditionTrack)
            : ((!tracks[controlTrack].muted.load()) && (!anySolo || tracks[controlTrack].solo.load()));
        const float vol = tracks[controlTrack].volume.load() * masterVolume.load();
        const float pan = juce::jlimit(-1.0f, 1.0f, tracks[controlTrack].pan.load());
        const float leftPanGain = pan > 0.0f ? (1.0f - pan) : 1.0f;
        const float rightPanGain = pan < 0.0f ? (1.0f + pan) : 1.0f;

        juce::MidiBuffer recordMonitorForTrack;
        recordMonitorForTrack.addEvents(styleRecordMonitorMidi[static_cast<size_t>(i)], 0, numSamples, 0);
        styleRecordMonitorMidi[static_cast<size_t>(i)].clear();
        {
            auto& slot = tracks[static_cast<size_t>(i)];
            const juce::ScopedLock useLock(slot.pluginUseLock);
            juce::AudioPluginInstance* inst = nullptr;
            {
                const juce::ScopedLock pointerLock(pluginInstanceLock);
                inst = slot.pluginInstance.get();
            }
            if (inst != nullptr) {
                juce::MidiBuffer slotMidi;
                for (const auto metadata : tracks[i].pendingMidi) {
                    const auto msg = metadata.getMessage();
                    const int pos = metadata.samplePosition;
                    slotMidi.addEvent(msg, pos);
                    if (msg.isNoteOnOrOff() && msg.getChannel() != 1) {
                        auto ch1Msg = msg;
                        ch1Msg.setChannel(1);
                        slotMidi.addEvent(ch1Msg, pos);
                    }
                }
                tracks[i].pendingMidi.clear();
                // Record monitoring is sent only to the assigned hosted VSTi.
                // Mirror every channel message to channel 1 for channel-agnostic instruments.
                for (const auto metadata : recordMonitorForTrack) {
                    const auto msg = metadata.getMessage();
                    const int pos = metadata.samplePosition;
                    slotMidi.addEvent(msg, pos);
                    if (msg.getChannel() > 0 && msg.getChannel() != 1) {
                        auto ch1Msg = msg;
                        ch1Msg.setChannel(1);
                        slotMidi.addEvent(ch1Msg, pos);
                    }
                }
                for (const auto metadata : stylePreviewForTrack) {
                    const auto msg = metadata.getMessage();
                    const int pos = metadata.samplePosition;
                    slotMidi.addEvent(msg, pos);
                    if (msg.isNoteOnOrOff() && msg.getChannel() != 1) {
                        auto ch1Msg = msg;
                        ch1Msg.setChannel(1);
                        slotMidi.addEvent(ch1Msg, pos);
                    }
                }
                if (i < 8)
                    slotMidi.addEvents(soloMidiByTrack[i], 0, numSamples, 0);

                // Apply queued style Program Change messages on channel 1 of each
                // hosted instrument. Each arranger slot owns its own plugin instance,
                // and style notes are also mirrored to channel 1 for channel-agnostic VSTi.
                if (tracks[i].pendingProgramChange.exchange(false)) {
                    const int bankMsb = juce::jlimit(0, 127, tracks[i].pendingProgramBankMsb.load());
                    const int bankLsb = juce::jlimit(0, 127, tracks[i].pendingProgramBankLsb.load());
                    const int program = juce::jlimit(0, 127, tracks[i].pendingProgramNumber.load());
                    slotMidi.addEvent(juce::MidiMessage::controllerEvent(1, 0, bankMsb), 0);
                    slotMidi.addEvent(juce::MidiMessage::controllerEvent(1, 32, bankLsb), 0);
                    slotMidi.addEvent(juce::MidiMessage::programChange(1, program), 0);
                }

                const int totalCh = juce::jmax(inst->getTotalNumOutputChannels(), 2);
                if (trackBuf.getNumChannels() < totalCh)
                    trackBuf.setSize(totalCh, numSamples, true, true, false);
                inst->processBlock(trackBuf, slotMidi);
            } else {
                // Empty VSTi slot: discard MIDI and produce silence. Never fall back to INT/internal synth.
                tracks[i].pendingMidi.clear();
                for (auto& voice : voices)
                    if (voice.trackIndex == i) voice.active = false;
            }
        }

        const int numCh = juce::jmin(2, buffer.getNumChannels());
        float maxChannelRms = 0.0f;
        for (int ch = 0; ch < numCh; ++ch) {
            const float* src = trackBuf.getReadPointer(ch);
            float* dst = buffer.getWritePointer(ch);
            const float channelPan = (ch == 0 ? leftPanGain : rightPanGain);
            double chSumSquares = 0.0;
            for (int s = 0; s < numSamples; ++s) {
                const float outSample = audible ? (src[s] * vol * channelPan) : 0.0f;
                dst[s] += outSample;
                chSumSquares += static_cast<double>(outSample) * static_cast<double>(outSample);
            }
            if (numSamples > 0 && audible) {
                const float chRms = static_cast<float>(std::sqrt(chSumSquares / static_cast<double>(numSamples)));
                maxChannelRms = juce::jmax(maxChannelRms, chRms);
            }
        }
        // Calibrated post-fader max-channel RMS with inter-block decay so hard-panned
        // tracks read accurately and fast drum/piano transients are not skipped at 15 Hz.
        if (!audible) {
            tracks[i].outputLevel.store(0.0f);
        } else {
            const float prev = tracks[i].outputLevel.load();
            const float held = (maxChannelRms >= prev) ? maxChannelRms : (prev * 0.88f);
            tracks[i].outputLevel.store(held < 0.00001f ? 0.0f : held);
        }
    }

    if (styleRecordCountingIn.load()) {
        const double beatsPerBar = juce::jmax(1.0,
            static_cast<double>(styleParser.timeSigNum) * 4.0 / juce::jmax(1, styleParser.timeSigDen));
        const double target = styleRecordCountInBars.load() * beatsPerBar;
        const double elapsed = styleRecordCountInElapsed.load() + beatsPerSample * numSamples;
        styleRecordCountInElapsed.store(elapsed);
        if (elapsed >= target) {
            styleRecordCountingIn.store(false);
            const bool waitForFirstKey = styleRecordWaitForFirstKey.load();
            styleRecordActive.store(!waitForFirstKey);
            styleRecordArmed.store(waitForFirstKey);
            styleRecordBeat.store(0.0);
        }
    }
    if (styleRecordActive.load())
        styleRecordBeat.store(styleRecordBeat.load() + beatsPerSample * numSamples);

    if ((styleMetronomeEnabled.load() || styleRecordCountingIn.load())
        && (styleRecordActive.load() || styleRecordCountingIn.load())) {
        const bool countingIn = styleRecordCountingIn.load();
        const double beatStart = countingIn
            ? styleRecordCountInElapsed.load() - beatsPerSample * numSamples
            : styleRecordBeat.load() - beatsPerSample * numSamples;
        const double pulseBeats = beatsPerSample * currentSampleRate * 0.030;
        for (int sample = 0; sample < numSamples; ++sample) {
            const double beatPosition = beatStart + beatsPerSample * sample;
            const double beatFraction = beatPosition - std::floor(beatPosition);
            if (beatFraction < pulseBeats) {
                const double beatsPerBar = static_cast<double>(styleParser.timeSigNum) * 4.0
                    / juce::jmax(1, styleParser.timeSigDen);
                const double beatInBar = beatPosition
                    - std::floor(beatPosition / beatsPerBar) * beatsPerBar;
                const bool downbeat = beatInBar < 0.5;
                const double frequency = downbeat ? 1900.0 : 1350.0;
                const double elapsedSeconds = beatFraction / juce::jmax(1.0e-9, beatsPerSample * currentSampleRate);
                const float envelope = static_cast<float>(std::exp(-elapsedSeconds * 95.0));
                const float click = static_cast<float>(std::sin(metronomeOscillatorPhase) * 0.11 * envelope);
                metronomeOscillatorPhase += juce::MathConstants<double>::twoPi * frequency / currentSampleRate;
                if (buffer.getNumChannels() > 0) buffer.addSample(0, sample, click);
                if (buffer.getNumChannels() > 1) buffer.addSample(1, sample, click);
            }
        }
    }

    if (stopAfterThisBlock)
        setPlaying(false);

    juce::ignoreUnused(clockTickCounter);
}

juce::AudioProcessorEditor* GalaxyHunterOneProcessor::createEditor() {
    return new GalaxyHunterOneEditor(*this);
}

void GalaxyHunterOneProcessor::getStateInformation(juce::MemoryBlock& destData) {
    juce::XmlElement state("UniversalArrangerState");
    state.setAttribute("stateVersion", 6);
    state.setAttribute("styleTimeSigNum", juce::jlimit(1, 16, styleParser.timeSigNum));
    state.setAttribute("styleTimeSigDen", juce::jlimit(1, 16, styleParser.timeSigDen));
    state.setAttribute("tempo", tempoBPM.load());
    state.setAttribute("leftHandReactionMs", juce::jlimit(5, 100, leftHandReactionMs.load()));
    state.setAttribute("arrangerStartMode", arrangerStartMode.load());
    {
        const juce::ScopedLock shortcutLock(keyboardShortcutStateLock);
        state.setAttribute("keyboardShortcutState", keyboardShortcutState);
    }
    state.setAttribute("chordMode", chordMode.load());
    state.setAttribute("splitPoint", splitPoint.load());
    state.setAttribute("soloSplitPoint1", soloSplitPoint1.load());
    state.setAttribute("soloSplitPoint2", soloSplitPoint2.load());
    for (int layer = 0; layer < 3; ++layer) {
        state.setAttribute("soloLayerLow" + juce::String(layer), soloLayerLow[static_cast<size_t>(layer)].load());
        state.setAttribute("soloLayerHigh" + juce::String(layer), soloLayerHigh[static_cast<size_t>(layer)].load());
    }
    state.setAttribute("soloZoneTrack0", soloZoneTrack[0].load());
    state.setAttribute("soloZoneTrack1", soloZoneTrack[1].load());
    state.setAttribute("soloZoneTrack2", soloZoneTrack[2].load());
    state.setAttribute("soloZoneSecondaryTrack0", soloZoneSecondaryTrack[0].load());
    state.setAttribute("soloZoneSecondaryTrack1", soloZoneSecondaryTrack[1].load());
    state.setAttribute("soloZoneSecondaryTrack2", soloZoneSecondaryTrack[2].load());
    state.setAttribute("soloLayerEnabled0", soloLayerEnabled[0].load() ? 1 : 0);
    state.setAttribute("soloLayerEnabled1", soloLayerEnabled[1].load() ? 1 : 0);
    state.setAttribute("soloLayerEnabled2", soloLayerEnabled[2].load() ? 1 : 0);
    state.setAttribute("liveInputTrack", liveInputTrack.load());
    state.setAttribute("autoFillIn", autoFillIn.load() ? 1 : 0);
    state.setAttribute("dawSync", dawSync.load() ? 1 : 0);
    state.setAttribute("preferredMainVariation", preferredMainVariation.load());
    state.setAttribute("masterTranspose", masterTranspose.load());
    state.setAttribute("pitchBendValue", pitchBendValue.load());
    state.setAttribute("modulationValue", modulationValue.load());
    state.setAttribute("masterVolume", masterVolume.load());
    state.setAttribute("stylePath", loadedStylePath);
    for (int channel = 0; channel < 16; ++channel) {
        auto* ch = state.createNewChildElement("StyleChannel");
        ch->setAttribute("index", channel);
        ch->setAttribute("program", styleParser.channelPrograms[static_cast<size_t>(channel)]);
        ch->setAttribute("bankMsb", styleParser.channelBankMsb[static_cast<size_t>(channel)]);
        ch->setAttribute("bankLsb", styleParser.channelBankLsb[static_cast<size_t>(channel)]);
        ch->setAttribute("volume", styleParser.channelVolumes[static_cast<size_t>(channel)]);
        ch->setAttribute("percussion", styleParser.channelIsPercussion[static_cast<size_t>(channel)] ? 1 : 0);
    }
    for (int sectionIndex = 0; sectionIndex < kStyleSectionCount; ++sectionIndex) {
        const auto& section = styleParser.sections[static_cast<size_t>(sectionIndex)];
        auto* sectionNode = state.createNewChildElement("StyleSection");
        sectionNode->setAttribute("index", sectionIndex);
        sectionNode->setAttribute("lengthBars", section.lengthBars);
        sectionNode->setAttribute("present", section.present ? 1 : 0);
        sectionNode->setAttribute("trackLoopBarsVersion", 1);
        for (int channel = 0; channel < 16; ++channel)
            sectionNode->setAttribute("trackLoopBars" + juce::String(channel),
                section.trackLoopBars[static_cast<size_t>(channel)]);
        for (const auto& event : section.events) {
            auto* note = sectionNode->createNewChildElement("Note");
            note->setAttribute("beatOffset", event.beatOffset);
            note->setAttribute("durationBeats", event.durationBeats);
            note->setAttribute("trackIndex", event.trackIndex);
            note->setAttribute("midiChannel", event.midiChannel);
            note->setAttribute("noteNumber", event.noteNumber);
            note->setAttribute("velocity", event.velocity);
        }
    }
    for (int i = 0; i < 24; ++i) {
        auto& track = tracks[static_cast<size_t>(i)];
        const juce::ScopedLock useLock(track.pluginUseLock);

        juce::AudioPluginInstance* instance = nullptr;
        juce::String pluginName;
        juce::String pluginIdentifier;
        juce::String descriptionXml;
        juce::String pluginState;
        {
            // Copy host-owned slot data while holding the pointer mutex, then
            // release it before calling into third-party VSTi code.
            const juce::ScopedLock pluginLock(pluginInstanceLock);
            instance = track.pluginInstance.get();
            pluginName = track.hostedPluginName;
            pluginIdentifier = track.hostedPluginIdentifier;
            descriptionXml = track.hostedPluginDescriptionXml;
            pluginState = track.pendingPluginStateBase64;
        }

        if (instance != nullptr) {
            juce::MemoryBlock pluginData;
            try {
                instance->getStateInformation(pluginData);
                // Some instruments legitimately return an empty state block.
                // Preserve the last known state instead of overwriting it with empty data.
                if (pluginData.getSize() > 0)
                    pluginState = juce::Base64::toBase64(pluginData.getData(), pluginData.getSize());
            } catch (...) {
                // Keep the last successfully captured or pending state for this instrument.
            }
        }

        auto* t = state.createNewChildElement("Track");
        t->setAttribute("index", i);
        t->setAttribute("muted", track.muted.load() ? 1 : 0);
        t->setAttribute("solo", track.solo.load() ? 1 : 0);
        t->setAttribute("volume", track.volume.load());
        t->setAttribute("pan", track.pan.load());
        t->setAttribute("transposeOctaves", track.octaveTranspose.load());
        t->setAttribute("pluginName", pluginName);
        t->setAttribute("pluginIdentifier", pluginIdentifier);
        t->setAttribute("pluginDescriptionXml", descriptionXml);
        t->setAttribute("pluginStateBase64", pluginState);
    }
    copyXmlToBinary(state, destData);
}

void GalaxyHunterOneProcessor::setStateInformation(const void* data, int sizeInBytes) {
    auto state = getXmlFromBinary(data, sizeInBytes);
    if (state == nullptr) return;

    // Serialize the complete preset replacement against timerCallback's restore snapshot
    // and request submission. Without this barrier, a timer callback can submit stale
    // instrument requests after a newer preset has already invalidated old generations.
    const juce::ScopedLock restoreLock(pluginRestoreLock);

    // Invalidate queued or currently running loads from the previous project state.
    // Otherwise an old asynchronous load could publish after the new preset is applied.
    for (size_t i = 0; i < pluginLoadGeneration.size(); ++i) {
        pluginLoadGeneration[i].fetch_add(1);
        pluginLoading[i].store(false);
    }

    tempoBPM.store(state->getDoubleAttribute("tempo", 120.0));
    styleParser.timeSigNum = juce::jlimit(1, 16, state->getIntAttribute("styleTimeSigNum", styleParser.timeSigNum));
    styleParser.timeSigDen = juce::jlimit(1, 16, state->getIntAttribute("styleTimeSigDen", styleParser.timeSigDen));
    const int savedStartMode = state->getIntAttribute("arrangerStartMode", 1);
    arrangerStartMode.store(savedStartMode == 2 ? static_cast<int>(ArrangerStartMode::SyncStart)
        : (savedStartMode == 3 ? static_cast<int>(ArrangerStartMode::PlayUntilStop)
                               : juce::jlimit(0, 1, savedStartMode)));
    {
        const juce::ScopedLock shortcutLock(keyboardShortcutStateLock);
        keyboardShortcutState = state->getStringAttribute("keyboardShortcutState");
    }
    const int savedChordMode = state->getIntAttribute("chordMode", 0);
    chordMode.store(savedChordMode == 1 ? 1 : 0);
    splitPoint.store(juce::jlimit(36, 108, state->getIntAttribute("splitPoint", 60)));
    soloSplitPoint1.store(state->getIntAttribute("soloSplitPoint1", 72));
    soloSplitPoint2.store(state->getIntAttribute("soloSplitPoint2", 84));
    const int legacySolo1 = juce::jlimit(splitPoint.load(), 108, state->getIntAttribute("soloSplitPoint1", 72));
    const int legacySolo2 = juce::jlimit(legacySolo1, 108, state->getIntAttribute("soloSplitPoint2", 84));
    for (int layer = 0; layer < 3; ++layer) {
        const int oldLow = layer == 0 ? splitPoint.load() : (layer == 1 ? legacySolo1 : legacySolo2);
        const int oldHigh = layer == 0 ? legacySolo1 - 1 : (layer == 1 ? legacySolo2 - 1 : 108);
        const juce::String lowName = "soloLayerLow" + juce::String(layer);
        const juce::String highName = "soloLayerHigh" + juce::String(layer);
        const int low = state->hasAttribute(lowName) ? state->getIntAttribute(lowName, oldLow) : oldLow;
        const int high = state->hasAttribute(highName) ? state->getIntAttribute(highName, oldHigh) : oldHigh;
        soloLayerLow[static_cast<size_t>(layer)].store(juce::jlimit(splitPoint.load(), 108, low));
        soloLayerHigh[static_cast<size_t>(layer)].store(juce::jlimit(soloLayerLow[static_cast<size_t>(layer)].load(), 108, high));
    }
    soloZoneTrack[0].store(juce::jlimit(0, 7, state->getIntAttribute("soloZoneTrack0", 0)));
    soloZoneTrack[1].store(juce::jlimit(0, 7, state->getIntAttribute("soloZoneTrack1", 1)));
    soloZoneTrack[2].store(juce::jlimit(0, 7, state->getIntAttribute("soloZoneTrack2", 2)));
    soloZoneSecondaryTrack[0].store(juce::jlimit(0, 7, state->getIntAttribute("soloZoneSecondaryTrack0", 3)));
    soloZoneSecondaryTrack[1].store(juce::jlimit(0, 7, state->getIntAttribute("soloZoneSecondaryTrack1", 4)));
    soloZoneSecondaryTrack[2].store(juce::jlimit(0, 7, state->getIntAttribute("soloZoneSecondaryTrack2", 5)));
    soloLayerEnabled[0].store(state->getIntAttribute("soloLayerEnabled0", 1) != 0);
    soloLayerEnabled[1].store(state->getIntAttribute("soloLayerEnabled1", 1) != 0);
    soloLayerEnabled[2].store(state->getIntAttribute("soloLayerEnabled2", 1) != 0);
    liveInputTrack.store(state->getIntAttribute("liveInputTrack", 0));
    autoFillIn.store(state->getIntAttribute("autoFillIn", 1) != 0);
    dawSync.store(state->getIntAttribute("dawSync", 0) != 0);
    leftHandReactionMs.store(juce::jlimit(5, 100, state->getIntAttribute("leftHandReactionMs", 15)));
    preferredMainVariation.store(juce::jlimit(static_cast<int>(SectionType::MainA), static_cast<int>(SectionType::MainD), state->getIntAttribute("preferredMainVariation", static_cast<int>(SectionType::MainA))));
    masterTranspose.store(juce::jlimit(-12, 12, state->getIntAttribute("masterTranspose", 0)));
    pitchBendValue.store(juce::jlimit(0, 16383, state->getIntAttribute("pitchBendValue", 8192)));
    modulationValue.store(juce::jlimit(0, 127, state->getIntAttribute("modulationValue", 0)));
    masterVolume.store(static_cast<float>(state->getDoubleAttribute("masterVolume", 0.9)));
    for (int channel = 0; channel < 16; ++channel) {
        styleParser.channelPrograms[static_cast<size_t>(channel)] = -1;
        styleParser.channelBankMsb[static_cast<size_t>(channel)] = 0;
        styleParser.channelBankLsb[static_cast<size_t>(channel)] = 0;
        styleParser.channelVolumes[static_cast<size_t>(channel)] = -1;
        styleParser.channelIsPercussion[static_cast<size_t>(channel)] = false;
    }
    const auto stylePath = state->getStringAttribute("stylePath");
    if (stylePath.isNotEmpty()) {
        juce::File f(stylePath);
        if (f.existsAsFile() && styleParser.loadFromFile(f)) {
            loadedStyleName = f.getFileName();
            loadedStylePath = f.getFullPathName();
            resetSectionSelectionToFirstAvailable();
        }
    }
    // The host's saved state is authoritative over the original metrum in the source style file.
    styleParser.timeSigNum = juce::jlimit(1, 16, state->getIntAttribute("styleTimeSigNum", styleParser.timeSigNum));
    styleParser.timeSigDen = juce::jlimit(1, 16, state->getIntAttribute("styleTimeSigDen", styleParser.timeSigDen));
    for (auto* child : state->getChildIterator()) {
        if (child->hasTagName("StyleChannel")) {
            const int channel = child->getIntAttribute("index", -1);
            if (channel >= 0 && channel < 16) {
                styleParser.channelPrograms[static_cast<size_t>(channel)] = child->getIntAttribute("program", -1);
                styleParser.channelBankMsb[static_cast<size_t>(channel)] = child->getIntAttribute("bankMsb", 0);
                styleParser.channelBankLsb[static_cast<size_t>(channel)] = child->getIntAttribute("bankLsb", 0);
                styleParser.channelVolumes[static_cast<size_t>(channel)] = child->getIntAttribute("volume", -1);
                styleParser.channelIsPercussion[static_cast<size_t>(channel)] = child->getIntAttribute("percussion", 0) != 0;
            }
        } else if (child->hasTagName("StyleSection")) {
            const int sectionIndex = child->getIntAttribute("index", -1);
            if (sectionIndex >= 0 && sectionIndex < kStyleSectionCount) {
                auto& section = styleParser.sections[static_cast<size_t>(sectionIndex)];
                section.lengthBars = juce::jlimit(1, 255, child->getIntAttribute("lengthBars", 1));
                section.present = child->getIntAttribute("present", 0) != 0;
                section.trackLoopBars.fill(1);
                const bool hasIndependentLoopSettings = child->getIntAttribute("trackLoopBarsVersion", 0) >= 1;
                for (int channel = 0; channel < 16; ++channel) {
                    const int savedBars = juce::jlimit(0, 8,
                        child->getIntAttribute("trackLoopBars" + juce::String(channel), 1));
                    // Older project states used 0 as the implicit default (SECTION).
                    // Migrate those defaults to 1 BAR; versioned 0 remains an explicit SECTION choice.
                    section.trackLoopBars[static_cast<size_t>(channel)] =
                        (!hasIndependentLoopSettings && savedBars == 0) ? 1 : savedBars;
                }
                section.events.clear();
                for (auto* note = child->getFirstChildElement(); note != nullptr; note = note->getNextElement()) {
                    if (!note->hasTagName("Note")) continue;
                    StyleEvent event;
                    event.beatOffset = juce::jmax(0.0, note->getDoubleAttribute("beatOffset", 0.0));
                    event.durationBeats = juce::jmax(0.0625, note->getDoubleAttribute("durationBeats", 0.25));
                    event.trackIndex = juce::jlimit(0, 15, note->getIntAttribute("trackIndex", 0));
                    event.midiChannel = juce::jlimit(1, 16, note->getIntAttribute("midiChannel", 1));
                    event.noteNumber = juce::jlimit(0, 127, note->getIntAttribute("noteNumber", 60));
                    event.velocity = juce::jlimit(1, 127, note->getIntAttribute("velocity", 90));
                    const double sectionBeats = section.lengthBars
                        * static_cast<double>(styleParser.timeSigNum) * 4.0
                        / juce::jmax(1, styleParser.timeSigDen);
                    event.durationBeats = juce::jmin(event.durationBeats, sectionBeats);
                    event.beatOffset = juce::jmin(event.beatOffset, juce::jmax(0.0, sectionBeats - event.durationBeats));
                    section.events.push_back(event);
                }
            }
        }
    }
    recalculateAutomaticOctaveTransposition();
    for (auto* t : state->getChildIterator()) {
        if (!t->hasTagName("Track")) continue;
        const int idx = t->getIntAttribute("index", -1);
        if (idx < 0 || idx >= 24) continue;
        auto& track = tracks[static_cast<size_t>(idx)];
        const juce::ScopedLock useLock(track.pluginUseLock);
        track.muted.store(t->getIntAttribute("muted", 0) != 0);
        track.solo.store(t->getIntAttribute("solo", 0) != 0);
        track.volume.store(static_cast<float>(t->getDoubleAttribute("volume", 0.75)));
        track.pan.store(static_cast<float>(t->getDoubleAttribute("pan", 0.0)));
        const int octaves = t->hasAttribute("transposeOctaves")
            ? t->getIntAttribute("transposeOctaves", 0)
            : juce::roundToInt(static_cast<float>(t->getIntAttribute("octave", 0)) / 12.0f);
        track.octaveTranspose.store(octaves);

        const auto savedPluginName = t->getStringAttribute("pluginName");
        const auto savedPluginIdentifier = t->getStringAttribute("pluginIdentifier");
        const auto savedDescriptionXml = t->getStringAttribute("pluginDescriptionXml");
        const auto savedPluginState = t->getStringAttribute("pluginStateBase64");

        std::unique_ptr<juce::AudioPluginInstance> obsoleteInstance;
        bool obsoleteWasPrepared = false;
        {
            const juce::ScopedLock pluginLock(pluginInstanceLock);
            // A preset may replace a previously loaded instrument or leave the slot empty.
            // Detach the old instance now so it cannot remain active if the new plug-in
            // cannot be resolved from the saved description.
            if (track.hostedPluginIdentifier != savedPluginIdentifier
                || savedPluginIdentifier.isEmpty()) {
                obsoleteInstance = std::move(track.pluginInstance);
                obsoleteWasPrepared = track.pluginPrepared;
                track.pluginPrepared = false;
                track.pendingMidi.clear();
                track.pendingProgramChange.store(false);
            }
            track.hostedPluginName = savedPluginName.equalsIgnoreCase("INT")
                ? juce::String{} : savedPluginName;
            track.hostedPluginIdentifier = savedPluginIdentifier;
            track.hostedPluginDescriptionXml = savedDescriptionXml;
            track.pendingPluginStateIdentifier = savedPluginIdentifier;
            track.pendingPluginStateBase64 = savedPluginState;
        }

        if (obsoleteInstance != nullptr) {
            if (obsoleteWasPrepared) {
                try { obsoleteInstance->releaseResources(); }
                catch (...) {}
            }
            obsoleteInstance.reset();
        }
    }
    {
        for (int i = 0; i < 24; ++i) {
            auto& track = tracks[static_cast<size_t>(i)];
            const juce::ScopedLock useLock(track.pluginUseLock);

            juce::AudioPluginInstance* instance = nullptr;
            juce::String pendingState;
            juce::String expectedIdentifier;
            {
                const juce::ScopedLock pluginLock(pluginInstanceLock);
                instance = track.pluginInstance.get();
                pendingState = track.pendingPluginStateBase64;
                expectedIdentifier = track.pendingPluginStateIdentifier;
            }
            if (instance == nullptr || pendingState.isEmpty())
                continue;

            // Both calls enter third-party plug-in code. Keep the per-slot use
            // lock for lifetime safety, but never hold the global instance lock.
            const auto currentIdentifier = instance->getPluginDescription().createIdentifierString();
            if (expectedIdentifier.isNotEmpty()
                && currentIdentifier.isNotEmpty()
                && expectedIdentifier != currentIdentifier)
                continue;

            juce::MemoryOutputStream decoded;
            if (juce::Base64::convertFromBase64(decoded, pendingState)) {
                instance->setStateInformation(decoded.getData(), static_cast<int>(decoded.getDataSize()));
                // Retain the serialized state as a fallback until a later
                // non-empty getStateInformation() snapshot replaces it.
            }
        }
    }
    pluginRestoreRequested.store(true);
    if (audioDevicePrepared.load())
        startTimer(1200);
    notifyStateChanged();
}
