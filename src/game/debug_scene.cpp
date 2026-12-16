#include "debug_scene.h"

DebugScene::DebugScene(const DebugToggles& options)
    : toggles_(options)
{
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

    const MissionRules allowed = rules();

    if (input.toggleMouse) {
        mouseCaptured_ = !mouseCaptured_;
    }

    // While the ship is destroyed nothing moves it and nothing fires.
    if (shipLife_.alive()) {
        steerShip(input, seconds, allowed);
    }

    // The scene's own time: the twinkle of the stars, the planets and the
    // lasers follow it.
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
    lasers_.update(sceneSeconds, bounds_);
    // The buoys turn; the one the reticle is on, if the ship is there,
    // goes on towards being found.
    std::optional<Sightline> sight;
    if (shipLife_.alive()) {
        sight = Sightline{viewPoint().eye, aimPoint()};
    }
    const int found = buoys_.update(sceneSeconds, sight);
    // The mission under way counts them, and moves on when its objective
    // has been reached for a while.
    if (mission_ && mission_->update(sceneSeconds, found)) {
        stageMicroMission();
    }
    // As many meteoroids as the level says, unless the micro mission wants
    // none; some head for the ship, if it is there.
    const std::optional<Vec3> ship = shipLife_.alive() ? std::optional<Vec3>(shipPose().position) : std::nullopt;
    if (allowed.meteoroids) {
        meteoroidField_.update(sceneSeconds, bounds_, difficulty_, ship, exploration_.radius);
    }
    // Once both have moved, the lasers break the meteoroids they touch, as
    // many times as the level of difficulty says.
    // Every meteoroid hit scores the points of its size, half of them out of
    // the defence sphere.
    for (const MeteoroidSize size : meteoroidField_.hitWith(lasers_, difficulty_)) {
        score_.add(pointsFor(size, shipInsideDefence()));
    }

    if (shipLife_.alive()) {
        guardShip(sceneSeconds);
    }
    // Destroyed, the ship comes back at the centre once it has waited and
    // no meteoroid is near: with its shield charged and its gaze as it was.
    const bool centreIsClear = !shipLife_.alive()
        && meteoroidField_.clearAround(bounds_.centre, ship_life::clearRadius);
    if (shipLife_.update(sceneSeconds, centreIsClear)) {
        camera_.setPosition(bounds_.centre);
        shield_.reset();
    }
    return DebugSceneRequest::None;
}

void DebugScene::steerShip(const DebugSceneInput& input, float seconds, const MissionRules& rules)
{
    CameraInput cameraInput = input.camera;
    if (!rules.canMove) {
        // Only looking round: the keys that move the ship do nothing.
        cameraInput.forward = 0.0f;
        cameraInput.right = 0.0f;
        cameraInput.up = 0.0f;
    }
    if (!mouseCaptured_) {
        // A free mouse is for leaving the window, not for looking around.
        cameraInput.lookRight = 0.0f;
        cameraInput.lookUp = 0.0f;
    }
    // Turning is immediate; moving is eased by the ship's motion.
    CameraInput turnOnly = cameraInput;
    turnOnly.forward = 0.0f;
    turnOnly.right = 0.0f;
    turnOnly.up = 0.0f;
    const float yawBefore = camera_.yaw();
    camera_.update(turnOnly, seconds);
    motion_.update(camera_.moveDirection(cameraInput), seconds);

    // The player cannot leave the exploration sphere: a step past its edge
    // is brought back onto it, and the ship stops pushing outwards, so it
    // slides along the edge.
    const Vec3 moved = camera_.position() + motion_.velocity() * seconds;
    const Vec3 kept = keepInside(exploration_, moved);
    if (!(kept == moved)) {
        motion_.stopGoingAlong(normalized(moved - exploration_.centre));
    }
    camera_.setPosition(kept);

    // It leans as it turns, and as it really moves forward or back.
    const float goingForward = dot(motion_.velocity(), camera_.forward()) / ShipMotion::topSpeed;
    bank_.update(camera_.yaw() - yawBefore, goingForward, seconds);

    // A left click fires, but only with the mouse captured: a free mouse
    // clicks to leave the window.
    if (input.fire && mouseCaptured_ && rules.canFire) {
        lasers_.fire(ship_, shipPose(), aimPoint());
    }
}

void DebugScene::guardShip(float sceneSeconds)
{
    // The shield charges, but only inside the defence sphere; fully
    // charged, it turns away the first meteoroid that touches it, and is spent.
    const Vec3 shipAt = shipPose().position;
    shield_.update(sceneSeconds, difficulty_, shipInsideDefence());
    // The ship's own speed counts: flying into a meteoroid is a knock too.
    const Vec3 shipVelocity = motion_.velocity();
    if (shield_.charged()) {
        if (const auto struck = meteoroidField_.bounceOffSphere(shipAt, shield::radius, shipVelocity)) {
            shield_.hit(*struck);
        }
        return;
    }
    // Without it, a meteoroid that touches the hull bounces off whole, and
    // the ship is destroyed.
    if (meteoroidField_.bounceOffSphere(shipAt, ship_life::hullRadius, shipVelocity)) {
        shipLife_.destroy(shipAt);
        motion_.reset();
        bank_.reset();
    }
}

void DebugScene::reset()
{
    camera_ = FreeCamera{};
    clock_ = SceneClock{};
    bank_.reset();
    motion_.reset();
    lasers_.clear();
    meteoroidField_.clear();
    shield_.reset();
    shipLife_.reset();
    score_.reset();
    mission_.reset();
    buoys_ = Buoys(buoyPositions(bounds_.centre));
}

void DebugScene::startTutorial()
{
    reset();
    mission_.emplace(tutorialMission(bounds_.centre));
    stageMicroMission();
}

void DebugScene::stageMicroMission()
{
    buoys_ = Buoys(mission_->current().buoyPositions);
}

MissionRules DebugScene::rules() const
{
    return mission_ ? mission_->current().rules : MissionRules{};
}

const std::optional<MissionDirector>& DebugScene::missionDirector() const
{
    return mission_;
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
    return distantStars_;
}

SceneLight DebugScene::sceneLight(Vec3 centre)
{
    // The sun stands still: up and to the right of where the player first
    // looks (towards -Z), so that a small turn of the head finds it.
    SceneLight light;
    light.sunPosition = centre + normalized(Vec3{0.55f, 0.35f, -0.75f}) * sunDistance;
    return light;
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

const Buoys& DebugScene::buoys() const
{
    return buoys_;
}

Objective DebugScene::objective() const
{
    if (mission_) {
        return mission_->objective();
    }
    Objective objective;
    objective.name = "Guardati intorno";
    objective.description = "Individua i 4 indicatori muovendo il mouse";
    objective.counterLabel = "Indicatori individuati";
    objective.done = buoys_.spottedCount();
    objective.total = static_cast<int>(buoys_.buoys().size());
    objective.completed = objective.done == objective.total;
    return objective;
}

Vec3 DebugScene::firstGaze()
{
    return normalized(Vec3{-0.4f, -0.12f, -0.9f});
}

const ShipModel& DebugScene::ship() const
{
    return ship_;
}

ShipPose DebugScene::shipPose() const
{
    return tiltedPose(shipPoseOf(camera_), bank_.roll(), bank_.pitch());
}

Vec3 DebugScene::aimPoint() const
{
    return ::aimPoint(ship_, shipPose());
}

const std::vector<Meteoroid>& DebugScene::meteoroids() const
{
    return meteoroidField_.meteoroids();
}

const MeteoroidField& DebugScene::meteoroidField() const
{
    return meteoroidField_;
}

const Shield& DebugScene::shield() const
{
    return shield_;
}

const ShipLife& DebugScene::shipLife() const
{
    return shipLife_;
}

MeteoroidField& DebugScene::meteoroidFieldForTests()
{
    return meteoroidField_;
}

const Lasers& DebugScene::lasers() const
{
    return lasers_;
}

Vec3 DebugScene::shipVelocity() const
{
    return motion_.velocity();
}

ViewPoint DebugScene::viewPoint() const
{
    // From the ship as if it did not lean: the eye stays upright.
    return viewPointOf(shipPoseOf(camera_));
}

const std::vector<SystemPlanet>& DebugScene::planets() const
{
    return planets_;
}

std::vector<PlanetPlan> DebugScene::planetPlans() const
{
    std::vector<PlanetPlan> plans;
    for (const SystemPlanet& member : planets_) {
        plans.push_back(member.plan);
    }
    return plans;
}

const std::vector<PlanetParticles>& DebugScene::planetParticles() const
{
    return planetParticles_;
}

std::vector<PlanetPose> DebugScene::planetPoses() const
{
    std::vector<PlanetPose> poses;
    for (const SystemPlanet& member : planets_) {
        poses.push_back(poseAt(member.plan, bounds_.centre, clock_.elapsedSeconds()));
    }
    return poses;
}

const SceneLight& DebugScene::light() const
{
    return light_;
}

const FreeCamera& DebugScene::camera() const
{
    return camera_;
}

const BoundsSphere& DebugScene::bounds() const
{
    return bounds_;
}

const Score& DebugScene::score() const
{
    return score_;
}

bool DebugScene::shipInsideDefence() const
{
    return length(shipPose().position - bounds_.centre) <= bounds_.radius;
}

const BoundsSphere& DebugScene::exploration() const
{
    return exploration_;
}

float DebugScene::edgeWarning() const
{
    return ::edgeWarning(exploration_, camera_.position(), exploration_edge::warningDistance);
}

const PauseMenu& DebugScene::pauseMenu() const
{
    return pauseMenu_;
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
