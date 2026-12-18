#include "debug_panel.h"

#include <cmath>
#include <format>

namespace {

constexpr float degreesPerRadian = 57.2957795f;

// The keys of the debug scene and what they do, as the panel lists them.
const std::vector<std::string> keyLines = {
    "W / S        avanti / indietro",
    "A / D        sinistra / destra",
    "E / Q        su / giù",
    "Mouse        guardarsi intorno",
    "Clic         spara (tasto sinistro)",
    "Tab          cattura o libera il mouse",
    "Spazio       pausa / ripresa del tempo",
    "T            rallentatore",
    "N            un fotogramma avanti (in pausa)",
    "R            rimette a posto telecamera e tempo",
    "M            avvia il tutorial",
    "Esc          menu di pausa e opzioni",
};

// A number with one decimal. A value that rounds to zero reads "0.0", never
// "-0.0".
std::string oneDecimal(float value)
{
    if (std::fabs(value) < 0.05f) {
        value = 0.0f;
    }
    return std::format("{:.1f}", value);
}

// An angle in degrees, brought between -180 and 180 however many turns it
// has made.
float wrapDegrees(float degrees)
{
    float wrapped = std::fmod(degrees + 180.0f, 360.0f);
    if (wrapped < 0.0f) {
        wrapped += 360.0f;
    }
    return wrapped - 180.0f;
}

} // namespace

DebugPanelData debugPanelData(const DebugScene& scene, int framesPerSecond)
{
    const FreeCamera& camera = scene.camera();
    const BoundsSphere& sphere = scene.bounds();

    DebugPanelData data;
    data.framesPerSecond = framesPerSecond;
    data.cameraPosition = camera.position();
    data.yawDegrees = camera.yaw() * degreesPerRadian;
    data.pitchDegrees = camera.pitch() * degreesPerRadian;
    data.distanceFromCentre = length(camera.position() - sphere.centre);
    data.explorationRadius = scene.exploration().radius;
    data.insideDefence = scene.flight().shipInsideDefence();
    data.mouseCaptured = scene.isMouseCaptured();
    data.timePaused = scene.clock().isPaused();
    data.timeSlowMotion = scene.clock().isSlowMotion();
    data.sceneSeconds = scene.clock().elapsedSeconds();
    data.meteoroidsInFlight = static_cast<int>(scene.meteoroids().size());
    data.meteoroidsPassed = scene.meteoroidField().passed();
    data.meteoroidsDestroyed = scene.meteoroidField().destroyed();
    if (scene.flight().map().world) {
        data.impacts = static_cast<int>(scene.flight().craters().size());
    }
    data.shieldCharge = scene.shield().charge();
    data.shipDestroyed = scene.shipLife().destroyed();
    data.shipAlive = scene.shipLife().alive();
    return data;
}

std::vector<std::string> debugPanelLines(const DebugPanelData& data)
{
    std::vector<std::string> lines;

    lines.push_back(std::format("FPS {}", data.framesPerSecond));
    lines.push_back(std::format(
        "Posizione   x {}   y {}   z {}",
        oneDecimal(data.cameraPosition.x),
        oneDecimal(data.cameraPosition.y),
        oneDecimal(data.cameraPosition.z)));
    lines.push_back(std::format(
        "Sguardo   imbardata {}°   beccheggio {}°",
        oneDecimal(wrapDegrees(data.yawDegrees)),
        oneDecimal(data.pitchDegrees)));
    lines.push_back(std::format(
        "Distanza dal centro {} su {} ({})",
        oneDecimal(data.distanceFromCentre),
        oneDecimal(data.explorationRadius),
        data.insideDefence ? "dentro l'area di difesa" : "fuori dall'area di difesa"));
    lines.push_back(data.mouseCaptured
            ? "Mouse catturato (Tab per liberarlo)"
            : "Mouse libero (Tab per catturarlo)");

    if (data.timePaused) {
        lines.push_back("Tempo: in pausa");
    } else if (data.timeSlowMotion) {
        lines.push_back("Tempo: rallentato ×0,25");
    } else {
        lines.push_back("Tempo: normale");
    }
    lines.push_back(std::format("Tempo della scena {} s", oneDecimal(data.sceneSeconds)));
    lines.push_back(std::format("Meteoroidi in volo {}, passati {}, distrutti {}",
        data.meteoroidsInFlight, data.meteoroidsPassed, data.meteoroidsDestroyed));
    if (data.impacts) {
        lines.push_back(std::format("Impatti al suolo {}", *data.impacts));
    }
    if (data.shieldCharge >= 1.0f) {
        lines.push_back("Scudo: carico");
    } else {
        const int percent = static_cast<int>(data.shieldCharge * 100.0f);
        // Out of the defence area it does not charge.
        lines.push_back(data.insideDefence
                ? std::format("Scudo: {}%", percent)
                : std::format("Scudo: {}% (fuori dall'area di difesa, non si ricarica)", percent));
    }
    lines.push_back(std::format("Navetta distrutta {} volte{}", data.shipDestroyed,
        data.shipAlive ? "" : ", in attesa del ritorno"));

    lines.push_back("");
    lines.insert(lines.end(), keyLines.begin(), keyLines.end());
    return lines;
}
