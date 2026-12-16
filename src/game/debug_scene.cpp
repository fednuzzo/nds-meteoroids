#include "debug_scene.h"

DebugScene::DebugScene()
    : DebugScene(DebugToggles{})
{
}

DebugScene::DebugScene(const DebugToggles& options)
    : toggles_(options)
{
    flight_.setBuoys(buoyPositions(flight_.bounds().centre));
    flight_.setRings(ringCourse(flight_.bounds().centre));
    flight_.setAliens(alienPositions(flight_.bounds().centre));
    flight_.addBonus(Bonus{BonusKind::ShieldRecharge, bonusPosition(flight_.bounds().centre)});
}

DebugSceneRequest DebugScene::update(const DebugSceneInput& input, float seconds)
{
    if (pauseMenu_.isOpen()) {
        // The scene stands still: only the menu listens to the keys.
        const PauseChoice choice = pauseMenu_.update(input.menu);
        if (choice == PauseChoice::OpenOptions) {
            return DebugSceneRequest::OpenOptions;
        }
        if (choice == PauseChoice::BackToTitle) {
            return DebugSceneRequest::BackToTitle;
        }
        return DebugSceneRequest::None;
    }

    if (input.menu.back) {
        // Esc: the scene stops from this frame on.
        pauseMenu_.open();
        return DebugSceneRequest::None;
    }

    if (input.reset) {
        // Nothing else happens in this frame: the scene starts again clean.
        reset();
        return DebugSceneRequest::None;
    }

    if (input.startTutorial) {
        startTutorial();
        return DebugSceneRequest::None;
    }

    if (input.toggleMouse) {
        mouseCaptured_ = !mouseCaptured_;
    }

    // The scene's own time: the twinkle of the stars, the planets, the
    // lasers and the meteoroids follow it.
    if (input.togglePause) {
        clock_.togglePause();
    }
    if (input.toggleSlowMotion) {
        clock_.toggleSlowMotion();
    }
    if (input.stepFrame) {
        clock_.requestStep();
    }
    const float sceneSeconds = clock_.advance(seconds);

    FlightInput flightInput;
    flightInput.camera = input.camera;
    flightInput.fire = input.fire;
    if (!mouseCaptured_) {
        // A free mouse is for leaving the window, not for looking around,
        // and its clicks do not fire.
        flightInput.camera.lookRight = 0.0f;
        flightInput.camera.lookUp = 0.0f;
        flightInput.fire = false;
    }
    flight_.update(seconds, sceneSeconds, flightInput, difficulty_);
    return DebugSceneRequest::None;
}

void DebugScene::reset()
{
    clock_ = SceneClock{};
    flight_.reset();
    flight_.setBuoys(buoyPositions(flight_.bounds().centre));
    flight_.setRings(ringCourse(flight_.bounds().centre));
    flight_.setAliens(alienPositions(flight_.bounds().centre));
    flight_.addBonus(Bonus{BonusKind::ShieldRecharge, bonusPosition(flight_.bounds().centre)});
}

void DebugScene::startTutorial()
{
    reset();
    flight_.startMission(tutorialMission(flight_.bounds().centre, difficulty_));
}

std::vector<Vec3> DebugScene::buoyPositions(Vec3 centre)
{
    // The player starts looking towards -Z: left is -X, right +X, up +Y,
    // and behind +Z.
    return {
        centre + Vec3{-buoyDistance, 0.0f, 0.0f},
        centre + Vec3{buoyDistance, 0.0f, 0.0f},
        centre + Vec3{0.0f, buoyDistance, 0.0f},
        centre + Vec3{0.0f, 0.0f, buoyDistance},
    };
}

std::vector<RingGate> DebugScene::ringCourse(Vec3 centre)
{
    // The tutorial's: ahead (W), then to the side (A/D), then higher up (E/Q).
    return tutorialRings(centre);
}

const RingCourse& DebugScene::rings() const
{
    return flight_.rings();
}

std::vector<Vec3> DebugScene::alienPositions(Vec3 centre)
{
    // The tutorial's: to the left of the rings, well apart, nearer to
    // farther.
    return tutorialAliens(centre);
}

Vec3 DebugScene::bonusPosition(Vec3 centre)
{
    // Ahead and below the way to the first ring.
    return centre + Vec3{0.0f, -6.0f, -14.0f};
}

const Bonuses& DebugScene::bonuses() const
{
    return flight_.bonuses();
}

const AlienCourse& DebugScene::aliens() const
{
    return flight_.aliens();
}

Objective DebugScene::objective() const
{
    if (flight_.missionDirector()) {
        return flight_.missionDirector()->objective();
    }
    const Buoys& buoys = flight_.buoys();
    Objective objective;
    objective.name = "Guardati intorno";
    objective.description = "Individua i 4 indicatori muovendo il mouse";
    objective.counterLabel = "Indicatori individuati";
    objective.done = buoys.spottedCount();
    objective.total = static_cast<int>(buoys.buoys().size());
    objective.completed = objective.done == objective.total;
    return objective;
}

const Flight& DebugScene::flight() const
{
    return flight_;
}

const std::optional<MissionDirector>& DebugScene::missionDirector() const
{
    return flight_.missionDirector();
}

const FreeCamera& DebugScene::camera() const
{
    return flight_.camera();
}

const BoundsSphere& DebugScene::bounds() const
{
    return flight_.bounds();
}

const BoundsSphere& DebugScene::exploration() const
{
    return flight_.exploration();
}

float DebugScene::edgeWarning() const
{
    return flight_.edgeWarning();
}

const SceneClock& DebugScene::clock() const
{
    return clock_;
}

const DebugToggles& DebugScene::toggles() const
{
    return toggles_;
}

const std::vector<DistantStar>& DebugScene::distantStars() const
{
    return flight_.distantStars();
}

const SceneLight& DebugScene::light() const
{
    return flight_.light();
}

const std::vector<SystemPlanet>& DebugScene::planets() const
{
    return flight_.planets();
}

std::vector<PlanetPose> DebugScene::planetPoses() const
{
    return flight_.planetPoses();
}

const std::vector<PlanetParticles>& DebugScene::planetParticles() const
{
    return flight_.planetParticles();
}

const PauseMenu& DebugScene::pauseMenu() const
{
    return pauseMenu_;
}

const ShipModel& DebugScene::ship() const
{
    return flight_.ship();
}

ShipPose DebugScene::shipPose() const
{
    return flight_.shipPose();
}

ViewPoint DebugScene::viewPoint() const
{
    return flight_.viewPoint();
}

Vec3 DebugScene::shipVelocity() const
{
    return flight_.shipVelocity();
}

Vec3 DebugScene::aimPoint() const
{
    return flight_.aimPoint();
}

const Lasers& DebugScene::lasers() const
{
    return flight_.lasers();
}

const std::vector<Meteoroid>& DebugScene::meteoroids() const
{
    return flight_.meteoroids();
}

const MeteoroidField& DebugScene::meteoroidField() const
{
    return flight_.meteoroidField();
}

const Shield& DebugScene::shield() const
{
    return flight_.shield();
}

const ShipLife& DebugScene::shipLife() const
{
    return flight_.shipLife();
}

bool DebugScene::shipInsideDefence() const
{
    return flight_.shipInsideDefence();
}

const Score& DebugScene::score() const
{
    return flight_.score();
}

const Buoys& DebugScene::buoys() const
{
    return flight_.buoys();
}

MeteoroidField& DebugScene::meteoroidFieldForTests()
{
    return flight_.meteoroidFieldForTests();
}

void DebugScene::setToggles(const DebugToggles& toggles)
{
    toggles_ = toggles;
}

void DebugScene::setDifficulty(Difficulty difficulty)
{
    difficulty_ = difficulty;
}

Difficulty DebugScene::difficulty() const
{
    return difficulty_;
}

bool DebugScene::isMouseCaptured() const
{
    return mouseCaptured_ && !pauseMenu_.isOpen();
}
