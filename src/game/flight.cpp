#include "flight.h"

#include <algorithm>
#include <cmath>
#include <utility>

Flight::Flight(SpaceMap map)
    : map_(std::move(map))
{
    camera_.setPosition(bounds_.centre);
    if (map_.corridor) {
        meteoroidField_.comeDown(*map_.corridor,
            map_.world ? std::optional<WorldPlace>(placeOf(*map_.world, bounds_.centre)) : std::nullopt);
    }
    stageMap();
}

const SpaceMap& Flight::map() const
{
    return map_;
}

void Flight::stageMap()
{
    buoys_ = Buoys(map_.buoys);
    rings_ = RingCourse(map_.rings);
    aliens_ = AlienCourse(map_.aliens);
    bonuses_.clear();
    for (const Bonus& bonus : map_.bonuses) {
        bonuses_.add(bonus);
    }
}

void Flight::update(float realSeconds, float sceneSeconds, const FlightInput& input,
    Difficulty difficulty)
{
    const MissionRules allowed = rules();
    notice_.update(realSeconds);
    shotsFired_ = 0;
    explosions_ = 0;
    indicatorsReached_ = 0;
    bonusesTaken_ = 0;

    // While the ship is destroyed nothing moves it and nothing fires.
    if (shipLife_.alive()) {
        const Vec3 before = camera_.position();
        steerShip(input, realSeconds, allowed);
        // The ring whose turn it is counts when this step went through it.
        if (rings_.update(before, camera_.position())) {
            ++indicatorsReached_;
        }
    }

    elapsed_ += sceneSeconds;
    lasers_.update(sceneSeconds, bounds_);
    // A bonus the ship flies into is taken: the recharge fills the shield.
    const std::optional<Vec3> shipNow =
        shipLife_.alive() ? std::optional<Vec3>(shipPose().position) : std::nullopt;
    for (const Bonus& taken : bonuses_.update(sceneSeconds, shipNow)) {
        ++bonusesTaken_;
        if (taken.kind == BonusKind::ShieldRecharge) {
            const Vec3 towards = taken.position - *shipNow;
            shield_.recharge(length(towards) > 1e-4f ? normalized(towards) : camera_.forward());
        }
    }
    // The alien whose turn it is, hit by a laser, turns green.
    if (aliens_.update(sceneSeconds, lasers_)) {
        ++indicatorsReached_;
    }
    // The buoys turn; the one the reticle is on, if the ship is there,
    // goes on towards being found.
    std::optional<Sightline> sight;
    if (shipLife_.alive()) {
        sight = Sightline{viewPoint().eye, aimPoint()};
    }
    indicatorsReached_ += buoys_.update(sceneSeconds, sight);
    // As many meteoroids as the level says, unless the micro mission wants
    // none; some head for the ship, if it is there.
    const std::optional<Vec3> ship = shipLife_.alive() ? std::optional<Vec3>(shipPose().position) : std::nullopt;
    // Those there move on either way (the tutorial's slow one, say).
    meteoroidField_.update(sceneSeconds, bounds_, difficulty, ship, exploration_.radius,
        allowed.meteoroids);
    updateImpacts(sceneSeconds);
    // Once both have moved, the lasers break the meteoroids they touch, as
    // many times as the level of difficulty says.
    // Every meteoroid hit scores the points of its size, half of them out of
    // the defence sphere.
    const std::vector<MeteoroidSize> hit = meteoroidField_.hitWith(lasers_, difficulty);
    const int hitsNow = static_cast<int>(hit.size());
    for (const MeteoroidSize size : hit) {
        score_.add(pointsFor(size, shipInsideDefence()));
        ++explosions_;
    }
    // In a micro mission that counts them, each meteoroid hit is reached too.
    const bool countsMeteoroids = mission_ && mission_->current().meteoroidHits > 0;
    if (countsMeteoroids) {
        indicatorsReached_ += hitsNow;
    }
    bool shieldKnocked = false;
    if (shipLife_.alive()) {
        shieldKnocked = guardShip(sceneSeconds, difficulty);
    }
    indicatorsReached_ += stepShieldDrill(shieldKnocked, bonusesTaken_);
    if (stepLeaveAndReturn()) {
        ++indicatorsReached_;
    }
    // Destroyed, the ship comes back at the centre once it has waited and
    // no meteoroid is near: with its shield charged and its gaze as it was.
    // There is no game over.
    const std::optional<Vec3> place = shipLife_.alive() ? std::nullopt : returnPlace();
    if (shipLife_.update(sceneSeconds, place.has_value())) {
        camera_.setPosition(*place);
        shield_.reset();
    }

    glare_.update(wantedGlare(), realSeconds);
    signal_.update(map_.corridor && meteoroidsComing(), sceneSeconds);

    // Last, the mission under way counts what was reached in this step
    // (buoys, rings, aliens, meteoroid hits, the shield drill), and moves on
    // when its objective has been reached for a while.
    if (mission_ && mission_->update(sceneSeconds, indicatorsReached_)) {
        stageMicroMission();
    }
}

void Flight::steerShip(const FlightInput& input, float seconds, const MissionRules& rules)
{
    CameraInput cameraInput = input.camera;
    if (!rules.canMove) {
        // Only looking round: the keys that move the ship do nothing.
        cameraInput.forward = 0.0f;
        cameraInput.right = 0.0f;
        cameraInput.up = 0.0f;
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

    if (input.fire && rules.canFire && lasers_.fire(ship_, shipPose(), firingPoint())) {
        ++shotsFired_;
    }
}

bool Flight::guardShip(float sceneSeconds, Difficulty difficulty)
{
    // The shield charges, but only inside the defence sphere; fully
    // charged, it turns away the first meteoroid that touches it, and is spent.
    const Vec3 shipAt = shipPose().position;
    shield_.update(sceneSeconds, difficulty, shipInsideDefence());
    // The ship's own speed counts: flying into a meteoroid is a knock too.
    const Vec3 shipVelocity = motion_.velocity();
    if (shield_.charged()) {
        if (const auto struck = meteoroidField_.bounceOffSphere(shipAt, shield::radius, shipVelocity)) {
            shield_.hit(struck->towards);
            if (struck->unmoved) {
                // Too heavy to turn away: it is the ship that is thrown off.
                camera_.setPosition(keepInside(
                    exploration_, camera_.position() - struck->towards * struck->overlap));
                motion_.knock(struck->velocity - struck->towards * knockSpeed);
            }
            return true;
        }
        return false;
    }
    // Without it, a meteoroid that touches the hull bounces off whole, and
    // the ship is destroyed.
    if (meteoroidField_.bounceOffSphere(shipAt, ship_life::hullRadius, shipVelocity)) {
        shipLife_.destroy(shipAt);
        ++explosions_;
        motion_.reset();
        bank_.reset();
    }
    return false;
}

void Flight::launchDrillMeteoroid()
{
    const Vec3 ship = shipPose().position;
    const Vec3 at = ship + camera_.forward() * tutorial::drillMeteoroidAhead;
    Meteoroid meteoroid = makeMeteoroid(0, MeteoroidSize::Large, drillMeteoroidSeed, at);
    meteoroid.velocity = normalized(ship - at) * speedOf(MeteoroidSize::Large);
    meteoroidField_.add(meteoroid);
    drillMeteoroidId_ = meteoroidField_.meteoroids().back().id;
}

bool Flight::stepLeaveAndReturn()
{
    if (!awaitingReturn_ || rings_.passedCount() == 0 || !shipLife_.alive()) {
        return false;
    }
    if (!shipInsideDefence()) {
        return false;
    }
    awaitingReturn_ = false;
    return true;
}

int Flight::stepShieldDrill(bool shieldKnocked, int bonusesTaken)
{
    switch (drill_) {
    case DrillStage::None:
    case DrillStage::Done:
        return 0;
    case DrillStage::Incoming: {
        if (shieldKnocked) {
            // Turned away: now the recharge shows ahead and higher up, off
            // the way the meteoroid goes on, so as not to meet it again.
            drill_ = DrillStage::RechargeOut;
            const Vec3 way = normalized(camera_.forward() + cross(camera_.right(), camera_.forward()));
            const Vec3 at = shipPose().position + way * tutorial::drillBonusAhead;
            bonuses_.add(Bonus{BonusKind::ShieldRecharge, at});
            return 1;
        }
        // Dodged: once it has gone by, another one comes.
        if (!shipLife_.alive()) {
            return 0;
        }
        const Vec3 ship = shipPose().position;
        const auto& all = meteoroidField_.meteoroids();
        const auto it = std::find_if(all.begin(), all.end(),
            [&](const Meteoroid& m) { return m.id == drillMeteoroidId_; });
        const bool wentBy = it == all.end()
            || (dot(it->position - ship, it->velocity) > 0.0f
                && length(it->position - ship) > tutorial::drillBonusAhead);
        if (wentBy) {
            launchDrillMeteoroid();
        }
        return 0;
    }
    case DrillStage::RechargeOut:
        if (bonusesTaken > 0) {
            drill_ = DrillStage::Done;
            return 1;
        }
        return 0;
    }
    return 0;
}

void Flight::reset()
{
    camera_ = FreeCamera{};
    camera_.setPosition(bounds_.centre);
    bank_.reset();
    motion_.reset();
    lasers_.clear();
    meteoroidField_.clear();
    impacts_.clear();
    craters_.clear();
    largestLanding_.reset();
    shield_.reset();
    shipLife_.reset();
    score_.reset();
    mission_.reset();
    stageMap();
    drill_ = DrillStage::None;
    awaitingReturn_ = false;
    notice_.stop();
    glare_.reset();
    signal_.reset();
    elapsed_ = 0.0f;
}

void Flight::startMission(Mission mission)
{
    mission_.emplace(std::move(mission));
    stageMicroMission();
}

const RingCourse& Flight::rings() const
{
    return rings_;
}

const AlienCourse& Flight::aliens() const
{
    return aliens_;
}

const Bonuses& Flight::bonuses() const
{
    return bonuses_;
}

int Flight::bonusesTaken() const
{
    return bonusesTaken_;
}

void Flight::stageMicroMission()
{
    buoys_ = Buoys(mission_->current().buoyPositions);
    rings_ = RingCourse(mission_->current().rings);
    aliens_ = AlienCourse(mission_->current().aliens);
    bonuses_.clear();
    drill_ = DrillStage::None;
    awaitingReturn_ = false;
    // Leaving and coming back: a spent shield, and a ring out of the defence
    // sphere, straight ahead along the level, facing outwards.
    if (mission_->current().leaveAndReturn) {
        const Vec3 forward = camera_.forward();
        Vec3 level{forward.x, 0.0f, forward.z};
        level = length(level) > 1e-3f ? normalized(level) : Vec3{0.0f, 0.0f, -1.0f};
        shield_.hit(level * -1.0f);
        rings_ = RingCourse({RingGate{bounds_.centre + level * tutorial::exitRingDistance, level}});
        awaitingReturn_ = true;
    }
    // The shield drill: a charged shield, and a meteoroid heading for the ship.
    if (mission_->current().shieldDrill) {
        meteoroidField_.clear();
        shield_.reset();
        launchDrillMeteoroid();
        drill_ = DrillStage::Incoming;
    }
    // A slow meteoroid ahead of the ship, alone, drifting across its view.
    if (const auto ahead = mission_->current().slowMeteoroidAhead) {
        meteoroidField_.clear();
        const Vec3 at = shipPose().position + camera_.forward() * *ahead;
        Meteoroid meteoroid = makeMeteoroid(0, MeteoroidSize::Large, firstMeteoroidSeed, at);
        meteoroid.slow = true;
        meteoroid.velocity = camera_.right() * meteoroid_field::slowSpeed;
        meteoroidField_.add(meteoroid);
    }
    notice_.start();
}

std::vector<Vec3> Flight::slowMeteoroids() const
{
    std::vector<Vec3> positions;
    for (const Meteoroid& meteoroid : meteoroidField_.meteoroids()) {
        if (meteoroid.slow) {
            positions.push_back(meteoroid.position);
        }
    }
    return positions;
}

bool Flight::showsDefenceSphere() const
{
    return mission_ && mission_->current().showDefenceSphere;
}

const MissionNotice& Flight::missionNotice() const
{
    return notice_;
}

const std::optional<MissionDirector>& Flight::missionDirector() const
{
    return mission_;
}

MissionRules Flight::rules() const
{
    return mission_ ? mission_->current().rules : MissionRules{};
}

float Flight::elapsedSeconds() const
{
    return elapsed_;
}

int Flight::shotsFired() const
{
    return shotsFired_;
}

int Flight::explosions() const
{
    return explosions_;
}

int Flight::dents() const
{
    return meteoroidField_.dents();
}

int Flight::indicatorsReached() const
{
    return indicatorsReached_;
}

std::vector<SystemPlanet> Flight::makeSkyOf(const SpaceMap& map)
{
    const Vec3 centre = map.defence.centre;
    if (!map.world) {
        return makePlanetSystem(centre, map.planetSystemSeed, normalized(map.earthTowards));
    }
    // Each one just beyond the horizon of the world below, as large as it
    // must be to look as wide as the map says, and as good as still.
    std::vector<SystemPlanet> planets;
    for (const SkyPlanet& body : map.skyPlanets) {
        PlanetPlan plan;
        plan.kind = body.kind;
        plan.surfaceSeed = body.seed;
        plan.orbit.distance = 1.2f * horizonDistance(*map.world);
        plan.radius = plan.orbit.distance * std::sin(body.acrossDegrees * 0.5f * 3.14159265f / 180.0f);
        plan.orbit.start = normalized(body.towards);
        plan.orbit.axis = normalized(cross(plan.orbit.start, Vec3{0.0f, 1.0f, 0.0f}));
        plan.orbit.periodSeconds = 1e9f;
        plan.spin.periodSeconds = planet_system::longestSpinSeconds;
        planets.push_back(makeSystemPlanet(plan, centre));
    }
    return planets;
}

std::optional<WorldGround> Flight::makeWorld() const
{
    if (!map_.world) {
        return std::nullopt;
    }
    return WorldGround(*map_.world, bounds_.centre, map_.sunTowards);
}

void Flight::updateImpacts(float sceneSeconds)
{
    largestLanding_.reset();
    for (WorldImpact& impact : impacts_) {
        impact.seconds += sceneSeconds;
    }
    std::erase_if(impacts_,
        [](const WorldImpact& impact) { return impact.seconds >= world_fall::impactSeconds; });
    if (!map_.world) {
        return;
    }
    const Vec3 worldCentre = placeOf(*map_.world, bounds_.centre).centre;
    for (const MeteoroidField::Landing& landing : meteoroidField_.landings()) {
        const float size = radiusOf(landing.size);
        largestLanding_ = std::max(size, largestLanding_.value_or(0.0f));
        const float radius = craterRadiusFor(size);
        impacts_.push_back(
            {landing.at, normalized(landing.at - worldCentre), radius, landing.seed, 0.0f});
        craters_.push_back({landing.at, radius});
    }
}

std::optional<Vec3> Flight::returnPlace() const
{
    if (meteoroidField_.clearAround(bounds_.centre, ship_life::clearRadius)) {
        return bounds_.centre;
    }
    if (map_.corridor) {
        constexpr float step = 5.0f;
        for (float away = step; away <= map_.corridor->halfLength; away += step) {
            for (const float along : {-away, away}) {
                const Vec3 place = bounds_.centre + map_.corridor->flow * along;
                if (meteoroidField_.clearAround(place, ship_life::clearRadius)) {
                    return place;
                }
            }
        }
    }
    return std::nullopt;
}

const std::vector<WorldImpact>& Flight::impacts() const
{
    return impacts_;
}

std::optional<float> Flight::largestLanding() const
{
    return largestLanding_;
}

const std::vector<WorldCrater>& Flight::craters() const
{
    return craters_;
}

float Flight::wantedGlare() const
{
    const ViewPoint view = viewPoint();
    const Vec3 towards = normalized(light_.sunPosition - view.eye);
    const float glare = glareAt(std::acos(std::clamp(dot(towards, view.forward), -1.0f, 1.0f)));
    if (glare <= 0.0f) {
        return 0.0f;
    }
    std::vector<SunBlocker> blockers;
    const std::vector<PlanetPose> poses = planetPoses();
    for (std::size_t i = 0; i < poses.size(); ++i) {
        blockers.push_back({poses[i].centre, planets_[i].plan.radius});
    }
    for (const Meteoroid& meteoroid : meteoroidField_.meteoroids()) {
        if (meteoroid.visibility > 0.5f) {
            blockers.push_back({meteoroid.position, radiusOf(meteoroid.size)});
        }
    }
    return glare * sunShown(view.eye, light_.sunPosition, map_.sunRadius, blockers,
        shipLife_.alive() ? &ship_ : nullptr, shipPose());
}

float Flight::sunGlare() const
{
    return glare_.strength();
}

SceneLight Flight::sceneLight(const SpaceMap& map)
{
    SceneLight light;
    light.sunPosition = map.defence.centre + normalized(map.sunTowards) * map.sunDistance;
    return light;
}

const FreeCamera& Flight::camera() const
{
    return camera_;
}

const BoundsSphere& Flight::bounds() const
{
    return bounds_;
}

const BoundsSphere& Flight::exploration() const
{
    return exploration_;
}

float Flight::edgeWarning() const
{
    return ::edgeWarning(exploration_, camera_.position(), exploration_edge::warningDistance);
}

const std::vector<DistantStar>& Flight::distantStars() const
{
    return distantStars_;
}

const SceneLight& Flight::light() const
{
    return light_;
}

const std::vector<SystemPlanet>& Flight::planets() const
{
    return planets_;
}

std::vector<PlanetPlan> Flight::planetPlans() const
{
    std::vector<PlanetPlan> plans;
    for (const SystemPlanet& member : planets_) {
        plans.push_back(member.plan);
    }
    return plans;
}

std::vector<PlanetPose> Flight::planetPoses() const
{
    std::vector<PlanetPose> poses;
    for (const SystemPlanet& member : planets_) {
        poses.push_back(poseAt(member.plan, bounds_.centre, elapsed_));
    }
    return poses;
}

const std::vector<PlanetParticles>& Flight::planetParticles() const
{
    return planetParticles_;
}

const ShipModel& Flight::ship() const
{
    return ship_;
}

ShipPose Flight::shipPose() const
{
    return tiltedPose(shipPoseOf(camera_), bank_.roll(), bank_.pitch());
}

ViewPoint Flight::viewPoint() const
{
    // From the ship as if it did not lean: the eye stays upright.
    return viewPointOf(shipPoseOf(camera_));
}

Vec3 Flight::shipVelocity() const
{
    return motion_.velocity();
}

std::vector<WindStreak> Flight::windStreaks() const
{
    return ::windStreaks(windMotes_, viewPoint().eye, motion_.velocity());
}

Vec3 Flight::aimPoint() const
{
    return ::aimPoint(ship_, shipPose());
}

Vec3 Flight::firingPoint() const
{
    std::vector<AimTarget> targets;
    for (const Meteoroid& meteoroid : meteoroidField_.meteoroids()) {
        if (meteoroid.visibility > 0.5f) {
            targets.push_back({meteoroid.position, radiusOf(meteoroid.size)});
        }
    }
    if (const auto alien = aliens_.next()) {
        targets.push_back({alien->position, alien_target::hitRadius});
    }
    // Nothing nearer than the ship's own tip.
    const float nearest = ship_view::eyeBehind + 2.0f;
    return ::firingPoint(viewPoint().eye, aimPoint(), targets, nearest);
}

const Lasers& Flight::lasers() const
{
    return lasers_;
}

const std::vector<Meteoroid>& Flight::meteoroids() const
{
    return meteoroidField_.meteoroids();
}

const MeteoroidField& Flight::meteoroidField() const
{
    return meteoroidField_;
}

const Shield& Flight::shield() const
{
    return shield_;
}

const ShipLife& Flight::shipLife() const
{
    return shipLife_;
}

bool Flight::meteoroidsComing() const
{
    const std::vector<Meteoroid>& all = meteoroidField_.meteoroids();
    return std::any_of(all.begin(), all.end(), [](const Meteoroid& m) { return !m.gotPast; });
}

float Flight::corridorStrength() const
{
    return signal_.strength();
}

bool Flight::shipInsideDefence() const
{
    if (map_.corridor) {
        return insideCorridor(*map_.corridor, shipPose().position);
    }
    return length(shipPose().position - bounds_.centre) <= bounds_.radius;
}

const Score& Flight::score() const
{
    return score_;
}

const Buoys& Flight::buoys() const
{
    return buoys_;
}

MeteoroidField& Flight::meteoroidFieldForTests()
{
    return meteoroidField_;
}
