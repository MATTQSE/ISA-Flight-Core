# The flight model of Scripts/Game/ISA_FC_FlightModel.c + ISA_FC_Engine.c in Python, over flat ground at sea level,
# to try numbers without the game. Defaults are read from ISA_FC_Data.c, presets from Configs/Aircraft.
# A change of the model in the scripts must be made here too.
#   python -B tools/flight_sim.py            all presets
#   python -B tools/flight_sim.py F16C
import math
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
G = 9.80665
DT = 1 / 120
D2R = math.pi / 180


class Obj:
    pass


def value(text):
    parts = text.strip().strip('"').split()
    if not parts:
        return ""
    try:
        numbers = [float(p) for p in parts]
    except ValueError:
        return text.strip().strip('"')
    return numbers if len(numbers) == 3 else numbers[0]


def defaults():
    source = (ROOT / "Scripts/Game/ISA_FC_Data.c").read_text(encoding="utf-8")
    out = {}
    for name, body in re.findall(r"class (ISA_FC_\w+)\s*\{(.*?)\n\}", source, re.S):
        fields = {}
        for default, field in re.findall(r'\[Attribute\("([^"]*)"[^\n]*\]\s*\n\s*[\w<> ]+?\s(m_\w+);', body):
            fields[field] = value(default)
        out[name] = fields
    return out


def load(name):
    base = defaults()

    def make(cls):
        o = Obj()
        o.__dict__.update(base.get(cls, {}))
        return o

    data = make("ISA_FC_AircraftData")
    stack = [data]
    text = (ROOT / ("Configs/Aircraft/ISA_FC_%s.conf" % name)).read_text(encoding="utf-8")
    for line in text.splitlines()[1:]:
        line = line.strip()
        obj = re.match(r'(?:(m_\w+) )?(ISA_FC_\w+) "\{\w+\}" \{', line)
        if obj:
            child = make(obj.group(2))
            if obj.group(1):
                setattr(stack[-1], obj.group(1), child)
            else:
                stack[-1].append(child)
            stack.append(child)
        elif line.endswith("{"):
            items = []
            setattr(stack[-1], line.split()[0], items)
            stack.append(items)
        elif line == "}":
            if stack:
                stack.pop()
        elif line:
            key, rest = line.split(" ", 1)
            setattr(stack[-1], key, value(rest))
    return data


# vectors
def add(*v):
    return [sum(c) for c in zip(*v)]


def mul(v, s):
    return [c * s for c in v]


def sub(a, b):
    return [x - y for x, y in zip(a, b)]


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def length(v):
    return math.sqrt(dot(v, v))


def norm(v):
    n = length(v)
    return mul(v, 1 / n) if n > 1e-9 else v


def cross(a, b):
    return [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]


def clamp(v, lo, hi):
    return max(lo, min(hi, v))


def share(v, a, b):
    if b <= a:
        return 0 if v < a else 1
    return clamp((v - a) / (b - a), 0, 1)


def approach(v, t, step):
    return v + clamp(t - v, -step, step)


def lag(v, t, time, dt):
    return t if time <= 0 else v + (t - v) * clamp(dt / time, 0, 1)


def lerp(a, b, t):
    return a + (b - a) * t


def sign(v):
    return -1 if v < 0 else 1


def atmosphere(h):
    h = clamp(h, 0, 20000)
    t = 288.15 - 0.0065 * min(h, 11000)
    rho = 1.225 * (t / 288.15) ** 4.256 if h <= 11000 else 0.3639 * math.exp(-(h - 11000) / 6341.6)
    return rho, math.sqrt(1.4 * 287.05 * t)


class Aircraft:
    def __init__(self, d):
        self.d = d
        self.pos = [0, d.m_Mass.m_vCentreOfGravity[1], 0]
        self.vel = [0, 0, 0]
        self.right, self.up, self.fwd = [1, 0, 0], [0, 1, 0], [0, 0, 1]
        self.p = self.q = self.r = 0
        self.engine = "RUNNING"
        self.rpm = d.m_Engine.m_fIdleRpm
        self.ab = 0
        self.fuel = d.m_Mass.m_fFuelCapacity
        self.gear, self.flaps, self.airbrake = 1, 0, 0
        self.sweep, self.in_airbrake = 0, False
        self.ground = True
        self.crashed = False
        self.why = ""
        self.alpha = self.beta = self.speed = self.mach = 0
        self.load = 1
        self.thrust = 0
        self.touching = [True] * len(d.m_Gear.m_aWheels)
        # inputs
        self.in_pitch = self.in_roll = self.in_yaw = self.throttle = 0
        self.gear_down, self.in_flaps, self.brake, self.parking = True, 0, 0, False

    def mass(self):
        m = self.d.m_Mass
        return max(100, m.m_fEmptyMass + m.m_fPayload + self.fuel)

    def turned(self, o):
        return add(mul(self.right, o[0]), mul(self.up, o[1]), mul(self.fwd, o[2]))

    def point_velocity(self, o):
        rd = add(mul(self.fwd, -self.r), mul(self.up, -self.p))
        ud = add(mul(self.fwd, -self.q), mul(self.right, self.p))
        fd = add(mul(self.up, self.q), mul(self.right, self.r))
        return add(self.vel, mul(rd, o[0]), mul(ud, o[1]), mul(fd, o[2]))

    def orient(self, f, u):
        f = norm(f)
        u = sub(u, mul(f, dot(u, f)))
        if dot(u, u) < 1e-6:
            return
        u = norm(u)
        self.fwd, self.up, self.right = f, u, cross(u, f)

    def effective_mass(self, o, way, mass):
        m = self.d.m_Mass
        x, y, z = dot(way, self.right), dot(way, self.up), dot(way, self.fwd)
        pitch = y * o[2] - z * o[1]
        yaw = x * o[2] - z * o[0]
        roll = x * o[1] - y * o[0]
        return 1 / (1 / mass + pitch * pitch / m.m_fInertiaPitch + yaw * yaw / m.m_fInertiaYaw + roll * roll / m.m_fInertiaRoll)

    def apply_at(self, o, f):
        self.force = add(self.force, f)
        x, y, z = dot(f, self.right), dot(f, self.up), dot(f, self.fwd)
        self.mp += y * o[2] - z * o[1]
        self.my += x * o[2] - z * o[0]
        self.mr += x * o[1] - y * o[0]

    def wheel_offset(self, i):
        return sub(self.d.m_Gear.m_aWheels[i].m_vPosition, self.d.m_Mass.m_vCentreOfGravity)

    def load_share(self, i):
        zs = [self.wheel_offset(k)[2] for k in range(len(self.d.m_Gear.m_aWheels))]
        front = [z for z in zs if z >= 0]
        behind = [-z for z in zs if z < 0]
        if not front or not behind:
            return 1 / len(zs)
        f, b = sum(front) / len(front), sum(behind) / len(behind)
        total = max(0.1, f + b)
        return b / total / len(front) if zs[i] >= 0 else f / total / len(behind)

    def step_engine(self, rho, dt):
        e = self.d.m_Engine
        if self.crashed or self.fuel <= 0:
            self.engine = "OFF"
        if self.engine == "OFF":
            self.rpm = lag(self.rpm, 0, e.m_fSpoolDownTime * 3, dt)
            self.ab = 0
            return 0
        detent = clamp(e.m_fAfterburnerDetent, 0.1, 1)
        if e.m_fThrustAfterburner <= 0:
            detent = 1
        order = clamp(self.throttle / detent, 0, 1)
        target = e.m_fIdleRpm + (1 - e.m_fIdleRpm) * order
        self.rpm = lag(self.rpm, target, e.m_fSpoolDownTime if target < self.rpm else e.m_fSpoolUpTime, dt)
        burner = 0
        if detent < 1 and self.throttle > detent + 0.005 and self.rpm > 0.95:
            burner = e.m_fAfterburnerLeast + (1 - e.m_fAfterburnerLeast) * share(self.throttle, detent, 1)
        self.ab = lag(self.ab, burner, e.m_fAfterburnerTime, dt)
        power = share(self.rpm, e.m_fIdleRpm, 1)
        thin = (rho / 1.225) ** e.m_fDensityPower
        mach = self.mach
        fade = 1 - share(mach, e.m_fThrustMachLimit - 0.2, e.m_fThrustMachLimit)
        mil = e.m_fThrustMilitary * lerp(e.m_fIdleThrust, 1, power) * max(0, 1 + e.m_fRamMilitaryA * mach + e.m_fRamMilitaryB * mach * mach)
        full = e.m_fThrustAfterburner * max(0, 1 + e.m_fRamAfterburnerA * mach + e.m_fRamAfterburnerB * mach * mach)
        thrust = mil + max(0, full - mil) * self.ab if self.ab > 0.001 else mil
        flow = lerp(e.m_fFuelIdle, e.m_fFuelMilitary, power) + (e.m_fFuelAfterburner - e.m_fFuelMilitary) * self.ab
        self.fuel = max(0, self.fuel - flow * e.m_iCount * e.m_fFuelScale * dt)
        return thrust * thin * fade * e.m_iCount

    def crash(self, why):
        if not self.crashed:
            self.why = why
        self.crashed = True

    def step(self, dt=DT):
        d = self.d
        mass = self.mass()
        if not self.crashed:
            gear = self.gear
            if self.gear_down or not d.m_Gear.m_bRetractable:
                gear = 1
            elif not self.ground:
                gear = 0
            self.gear = approach(self.gear, gear, dt / max(0.1, d.m_Gear.m_fRetractTime))
            if self.rpm > 0.3:
                self.flaps = approach(self.flaps, max(clamp(self.in_flaps, 0, 2) * 0.5, self.auto_flaps()), dt * 0.35)
                self.airbrake = approach(self.airbrake, 1 if self.in_airbrake else 0, dt * 1.2)
            a = d.m_Aero
            want = share(self.mach, a.m_fSweepStartMach, a.m_fSweepEndMach) if a.m_bVariableSweep else 0
            self.sweep = approach(self.sweep, want, a.m_fSweepRate * dt)

        rho, sound = atmosphere(self.pos[1])
        speed = length(self.vel)
        alpha = beta = 0
        if speed > 2:
            alpha = math.atan2(-dot(self.vel, self.up), dot(self.vel, self.fwd))
            beta = math.asin(clamp(dot(self.vel, self.right) / speed, -1, 1))
        qbar = 0.5 * rho * speed * speed
        self.speed, self.alpha, self.beta, self.mach = speed, alpha, beta, speed / sound
        self.force = [0, 0, 0]
        self.mp = self.my = self.mr = 0
        self.step_air(qbar, alpha, beta)
        self.thrust = self.step_engine(rho, dt)
        e = d.m_Engine
        if e.m_fReverseThrust > 0 and self.ground and self.in_airbrake and speed > 15 and self.engine == "RUNNING":
            self.thrust = -e.m_fReverseThrust * e.m_fThrustMilitary * e.m_iCount
        self.force = add(self.force, mul(self.fwd, self.thrust))
        self.step_gear(mass, dt)
        self.air_time = 0 if self.ground else getattr(self, "air_time", 0) + dt
        self.step_structure(mass, dt)
        self.load = dot(self.force, self.up) / (mass * G)
        if d.m_Control.m_fBreakingG > 0 and not self.ground and abs(self.load) > d.m_Control.m_fBreakingG:
            self.crash("broke at %.1f g" % self.load)
        pa, ya, ra = self.step_controls(qbar, alpha, beta, mass)
        m = d.m_Mass
        pa += self.mp / m.m_fInertiaPitch
        ya += self.my / m.m_fInertiaYaw
        ra += self.mr / m.m_fInertiaRoll
        acc = mul(self.force, 1 / mass)
        acc[1] -= G
        self.vel = add(self.vel, mul(acc, dt))
        self.pos = add(self.pos, mul(self.vel, dt))
        self.q = clamp(self.q + pa * dt, -8, 8)
        self.r = clamp(self.r + ya * dt, -8, 8)
        self.p = clamp(self.p + ra * dt, -8, 8)
        f = add(self.fwd, mul(add(mul(self.up, self.q), mul(self.right, self.r)), dt))
        u = add(self.up, mul(add(mul(self.fwd, -self.q), mul(self.right, self.p)), dt))
        self.orient(f, u)
        if (self.ground and self.parking and not self.crashed and length(self.vel) < 0.3
                and self.thrust < d.m_Gear.m_fBrakeFriction * mass * G * 0.5):
            self.vel[0] = self.vel[2] = 0
            self.r = 0

    def auto_flaps(self):
        a = self.d.m_Aero
        if not a.m_bAutoFlaps or self.engine != "RUNNING":
            return 0
        rho = atmosphere(self.pos[1])[0]
        knots = length(self.vel) * math.sqrt(rho / 1.225) * 1.944
        if self.gear > 0.5:
            return 1 - share(knots, a.m_fAutoFlapGearFull, a.m_fAutoFlapGearNone)
        if self.ground:
            return 0
        return 1 - share(knots, a.m_fAutoFlapCleanFull, a.m_fAutoFlapCleanNone)

    def step_air(self, qbar, alpha, beta):
        if self.speed < 2:
            return
        a = self.d.m_Aero
        mach = self.mach
        swept = lerp(1, a.m_fSweptLift, self.sweep)
        flap_lift = a.m_fFlapLift * self.flaps * swept
        slope = a.m_fLiftSlope * swept * lerp(1, a.m_fSupersonicLiftFactor, share(mach, 1, 1.8))
        lift = a.m_fLiftZero + slope * alpha + flap_lift
        lift = clamp(lift, -a.m_fLiftMaxNegative, a.m_fLiftMax + flap_lift)
        past = share(abs(alpha) / D2R, a.m_fStallAngle, a.m_fStallAngle + a.m_fStallWidth)
        if past > 0:
            lift = lerp(lift, a.m_fFlatPlate * math.sin(2 * alpha), past)
        if abs(alpha) > 90 * D2R:
            lift *= 0.3
        height = self.pos[1]
        if 0 < height < a.m_fWingSpan:
            lift *= 1 + a.m_fGroundEffect * (1 - height / max(1, a.m_fWingSpan))
        if self.ground:
            lift *= 1 - a.m_fSpoilerLiftLoss * self.airbrake
        wave = 0
        if mach > a.m_fWaveDragStart:
            wave = a.m_fWaveDrag * share(mach, a.m_fWaveDragStart, a.m_fWaveDragPeak)
            if mach > a.m_fWaveDragPeak:
                wave = a.m_fWaveDrag * lerp(1, a.m_fWaveDragSupersonic, share(mach, a.m_fWaveDragPeak, a.m_fWaveDragPeak + 0.8))
        wave *= lerp(1, a.m_fSweptWaveDrag, self.sweep)
        induced = a.m_fInducedDrag * lerp(1, a.m_fSweptInducedDrag, self.sweep)
        drag = (a.m_fDragZero + a.m_fDragStores + induced * lift * lift + wave
                + a.m_fDragSeparated * (past * math.sin(alpha) ** 2 + math.sin(beta) ** 2)
                + a.m_fDragGear * self.gear + a.m_fDragAirbrake * self.airbrake + a.m_fFlapDrag * self.flaps)
        along = mul(self.vel, 1 / self.speed)
        force = qbar * a.m_fWingArea
        self.force = sub(self.force, mul(along, force * drag))
        way = cross(along, self.right)
        if dot(way, way) > 0.01:
            self.force = add(self.force, mul(norm(way), force * lift))
        self.force = sub(self.force, mul(self.right, force * a.m_fSideForce * clamp(beta, -0.5, 0.5)))

    def step_controls(self, qbar, alpha, beta, mass):
        c = self.d.m_Control
        ratio = qbar / max(1, c.m_fFullControlPressure)
        authority = 0 if self.crashed or self.rpm <= 0.3 else clamp(ratio, 0, 1)
        stability = min(ratio, 2)
        pitch, roll, yaw = clamp(self.in_pitch, -1, 1), clamp(self.in_roll, -1, 1), clamp(self.in_yaw, -1, 1)
        speed = max(self.speed, 40)
        adeg = alpha / D2R
        a = self.d.m_Aero
        past = share(abs(adeg), a.m_fStallAngle, a.m_fStallAngle + a.m_fStallWidth)
        if self.ground or self.speed < 20:
            past = 0
        fast = lerp(1, c.m_fSupersonicControl, share(self.mach, 1, 1.5))
        qacc_max = c.m_fMaxPitchAccel * D2R * fast
        qmax = c.m_fMaxPitchRate * D2R
        e = self.d.m_Engine
        vectored = 0
        if e.m_fVectorAngle > 0 and not self.crashed:
            vectored = max(0, self.thrust) * math.sin(e.m_fVectorAngle * D2R) * e.m_fVectorArm
        pv = vectored / self.d.m_Mass.m_fInertiaPitch
        yv = vectored / self.d.m_Mass.m_fInertiaYaw if e.m_bVectorYaw else 0
        if self.ground:
            lifting = clamp(authority * 1.7, 0, 1)
            want = pitch * 0.16
            pa = clamp((want - self.q) / 0.08, -qacc_max, qacc_max) * lifting + pitch * pv
            if pitch > 0 and self.mp < 0:
                pa -= self.mp / self.d.m_Mass.m_fInertiaPitch * lifting * pitch
        else:
            if c.m_bFlyByWire:
                level = self.up[1]
                load = level + pitch * (c.m_fMaxG - level) if pitch >= 0 else level + pitch * (level - c.m_fMinG)
                if c.m_fAoaGStart > 0 and adeg > c.m_fAoaGStart:
                    if adeg < c.m_fAoaGKnee:
                        most = lerp(c.m_fMaxG, c.m_fKneeG, share(adeg, c.m_fAoaGStart, c.m_fAoaGKnee))
                    else:
                        most = lerp(c.m_fKneeG, 1, share(adeg, c.m_fAoaGKnee, c.m_fMaxAoa))
                    load = min(load, max(most, level))
                order = G * ((load - level) + c.m_fGFeedback * (load - self.load)) / speed
                order = min(order, (c.m_fMaxAoa - adeg) * D2R * c.m_fAoaLimiterGain)
                order = max(order, (c.m_fMinAoa - adeg) * D2R * c.m_fAoaLimiterGain)
            else:
                trim = c.m_fTrimAoa * D2R
                if c.m_bAutoTrim:
                    needed = mass * G * self.up[1] / max(1, qbar * a.m_fWingArea)
                    swept = lerp(1, a.m_fSweptLift, self.sweep)
                    trim = (needed - a.m_fLiftZero - a.m_fFlapLift * self.flaps * swept) / max(0.5, a.m_fLiftSlope * swept)
                    trim = clamp(trim, -5 * D2R, (a.m_fStallAngle - 6) * D2R)
                order = pitch * qmax + (trim - alpha) * c.m_fPitchStability
            order = clamp(order, -qmax, qmax)
            if c.m_bFlyByWire and self.gear > 0.5:
                if c.m_bLandingGains:
                    order = pitch * 0.2 - max(0, adeg - c.m_fGearAoaKnee) * D2R * 1.2
                order = min(order, min(0.2, (c.m_fGearAoa - adeg) * D2R * c.m_fAoaLimiterGain))
            reach = qacc_max * authority + pv
            pa = clamp((order - self.q) / max(0.05, c.m_fPitchTime), -reach, reach) - self.q * (1 - authority) * 0.3
            if self.speed > 2:
                pa -= clamp(alpha, -1.5, 1.5) * c.m_fPitchStability * stability * max(past, 1 - authority)
            pa -= sign(alpha) * c.m_fStallPitchDown * past
        pmax = c.m_fMaxRollRate * D2R
        pacc = c.m_fMaxRollAccel * D2R * fast
        if self.gear > 0.5:
            pmax *= c.m_fGearRoll
        porder = roll * pmax * lerp(1, c.m_fHighAoaRoll, share(abs(adeg), 12, 28))
        if c.m_bRollOnPath and not self.ground and adeg > 5:
            limit = 0.55 / math.tan(min(alpha, 1.2))
            porder = clamp(porder, -limit, limit)
        ra = clamp((porder - self.p) / max(0.05, c.m_fRollTime), -pacc, pacc) * authority - self.p * (1 - authority) * 0.2
        ra += sign(beta) * c.m_fStallRollDrop * past
        rmax = c.m_fMaxYawRate * D2R
        racc = c.m_fMaxYawAccel * D2R
        if self.ground:
            ya = (yaw * racc - self.r / max(0.05, c.m_fYawTime)) * authority * 0.5
        else:
            pedal = yaw
            if c.m_fRudderFadeStart > 0:
                pedal *= 1 - share(abs(adeg), c.m_fRudderFadeStart, c.m_fRudderFadeEnd)
            order = pedal * rmax - self.right[1] * G / speed
            incidence = clamp(alpha, -0.3, 0.5)
            if c.m_bRollOnPath:
                order += self.p * math.tan(incidence)
            reach = racc * authority + yv
            ya = clamp((order - self.r) / max(0.05, c.m_fYawTime), -reach, reach) - self.r * (1 - authority) * 0.2
        if self.speed > 5:
            ya += clamp(beta, -1, 1) * c.m_fYawStability * stability
        return pa, ya, ra

    def step_gear(self, mass, dt):
        g = self.d.m_Gear
        self.ground = False
        count = len(g.m_aWheels)
        if self.gear < 0.95:
            return
        zs = [self.wheel_offset(w)[2] for w in range(count)]
        tightest = math.atan2(g.m_fSteerLoad * G * (max(0, max(zs)) - min(0, min(zs))), max(1, self.speed ** 2))
        steered, holding = 0, False
        wheelbase = max(0, max(zs)) - min(0, min(zs))
        for i, wheel in enumerate(g.m_aWheels):
            o = self.wheel_offset(i)
            place = add(self.pos, self.turned(o))
            depth = -place[1]
            if depth <= 0:
                self.touching[i] = False
                continue
            self.ground = True
            v = self.point_velocity(o)
            n = [0, 1, 0]
            sink = -dot(v, n)
            if not self.touching[i] and sink > g.m_fMaxSinkRate:
                self.crash("hard touch down %.1f m/s" % sink)
            self.touching[i] = True
            s = self.load_share(i)
            k = s * mass * G / max(0.02, g.m_fStaticCompression)
            heavy = self.effective_mass(o, n, mass) / count
            damper = min(2 * g.m_fDamping * math.sqrt(k * s * mass), 0.5 * heavy / dt)
            load = k * min(depth, g.m_fTravel) + damper * sink
            if depth > g.m_fTravel:
                load += k * 6 * (depth - g.m_fTravel)
            if load <= 0:
                continue
            load = min(load, mass * G * 8)
            ahead = sub(self.fwd, mul(n, dot(self.fwd, n)))
            if dot(ahead, ahead) < 0.01:
                self.apply_at(o, mul(n, load))
                continue
            ahead = norm(ahead)
            aside = cross(n, ahead)
            if wheel.m_fSteer and not self.crashed:
                fade = lerp(1, g.m_fSteerAtSpeed, share(self.speed, 5, g.m_fSteerFadeSpeed))
                angle = clamp(self.in_yaw, -1, 1) * min(wheel.m_fSteer * fade * D2R, tightest)
                ahead, aside = (add(mul(ahead, math.cos(angle)), mul(aside, math.sin(angle))),
                                sub(mul(aside, math.cos(angle)), mul(ahead, math.sin(angle))))
                holding = True
                steered = dot(v, self.fwd) * math.tan(angle) / max(1, wheelbase)
                if o[2] < 0:
                    steered = -steered
            brake = 0
            if wheel.m_bBrake:
                brake = 1 if self.parking else clamp(self.brake, 0, 1)
            slip, roll = dot(v, aside), dot(v, ahead)
            side_grip = min(g.m_fGripStiffness * load, 0.4 * self.effective_mass(o, aside, mass) / count / dt)
            roll_grip = min(g.m_fGripStiffness * load * 4, 0.4 * self.effective_mass(o, ahead, mass) / count / dt)
            side_limit = g.m_fSideFriction * load
            roll_limit = (g.m_fRollingFriction + g.m_fBrakeFriction * brake) * load
            if self.crashed:
                roll_limit = g.m_fSideFriction * load
            self.apply_at(o, add(mul(n, load), mul(ahead, clamp(-roll * roll_grip, -roll_limit, roll_limit))))
            raised = [o[0], o[1] * (1 - clamp(g.m_fTipResistance, 0, 1)), o[2]]
            self.apply_at(raised, mul(aside, clamp(-slip * side_grip, -side_limit, side_limit)))
        if holding and self.speed > 0.5:
            self.my += (steered - self.r) * g.m_fYawHold * self.d.m_Mass.m_fInertiaYaw

    def step_structure(self, mass, dt):
        s = self.d.m_Structure
        count = len(s.m_aPoints)
        for i, point in enumerate(s.m_aPoints):
            o = sub(point.m_vPosition, self.d.m_Mass.m_vCentreOfGravity)
            place = add(self.pos, self.turned(o))
            depth = -place[1]
            if depth <= 0:
                continue
            v = self.point_velocity(o)
            n = [0, 1, 0]
            sink = -dot(v, n)
            sliding = add(v, mul(n, sink))
            slide = length(sliding)
            # gear down a touching point scrapes, only a blow breaks her; gear up a fast slide does too
            impact = s.m_fCrashImpactSpeed * (2 if self.gear > 0.95 else 1)
            if sink > impact or (self.gear <= 0.95 and slide > s.m_fCrashSlideSpeed):
                self.crash("point %d sink %.1f slide %.1f" % (i, sink, slide))
            heavy = self.effective_mass(o, n, mass) / count
            load = heavy * (300 * min(depth, 0.5) + 25 * sink)
            if load <= 0:
                continue
            force = mul(n, load)
            if slide > 0.01:
                grip = min(s.m_fSlideFriction * load, slide * 0.4 * mass / count / dt)
                force = sub(force, mul(sliding, grip / slide))
            self.apply_at(o, force)

    # read outs
    def pitch_deg(self):
        return math.asin(clamp(self.fwd[1], -1, 1)) / D2R

    def bank_deg(self):
        return math.atan2(-self.right[1], self.up[1]) / D2R

    def run(self, seconds, fly=None):
        for _ in range(int(seconds / DT)):
            if fly:
                fly(self)
            self.step()


# ---------------------------------------------------------------------------------------------------- trials
def airborne(d, height, speed):
    a = Aircraft(d)
    a.pos = [0, height, 0]
    a.vel = [0, 0, speed]
    a.gear, a.gear_down, a.ground = 0, False, False
    a.rpm, a.throttle = 1, 0.8
    return a


def hold(a, climb=0.0, bank=0.0):
    # a simple pilot: holds a climb rate and a bank angle
    a.in_roll = clamp((bank - a.bank_deg()) * 0.02, -1, 1)
    base = (1 / max(0.3, a.up[1]) - a.up[1]) / (a.d.m_Control.m_fMaxG - 1)
    a.in_pitch = clamp(base + (climb - a.vel[1]) * 0.006, -0.5, 1)


def stall_speed(d, flaps):
    a = d.m_Aero
    mass = d.m_Mass.m_fEmptyMass + d.m_Mass.m_fPayload + d.m_Mass.m_fFuelCapacity
    return math.sqrt(2 * mass * G / (1.225 * a.m_fWingArea * (a.m_fLiftMax + a.m_fFlapLift * flaps)))


def trial(name):
    d = load(name)
    out = ["== %s (%s)  stall with full flaps %.0f kt" % (name, d.m_sName, stall_speed(d, 1) * 1.944)]

    a = Aircraft(d)
    a.parking, a.throttle = True, 0
    a.run(20)
    out.append("parked 20 s: moved %.2f m, drift speed %.3f m/s, pitch %.2f deg, CG height %.2f, crashed=%s %s"
               % (math.hypot(a.pos[0], a.pos[2]), a.speed, a.pitch_deg(), a.pos[1], a.crashed, a.why))

    a = Aircraft(d)
    a.throttle = 0.3
    a.run(8)
    a.throttle, a.in_yaw = 0.15, 1
    a.run(8)
    out.append("taxi with full right pedal: speed %.1f m/s, heading %.0f deg, bank %.2f, crashed=%s %s"
               % (a.speed, math.degrees(math.atan2(a.fwd[0], a.fwd[2])), a.bank_deg(), a.crashed, a.why))

    a = Aircraft(d)
    a.throttle, a.in_flaps = 1.0, 1
    lift_off = None
    stall = stall_speed(d, 0.5)
    rotate_at = stall * 1.15
    max_pitch = 0
    for i in range(int(60 / DT)):
        if a.speed > rotate_at:
            a.in_pitch = clamp((12 - a.pitch_deg()) * 0.12 - a.q * 1.5, -0.3, 1)
        a.step()
        max_pitch = max(max_pitch, a.pitch_deg())
        if lift_off is None and not a.ground and a.pos[1] > d.m_Mass.m_vCentreOfGravity[1] + 1:
            lift_off = (i * DT, a.speed, a.pos[2])
            break
    if lift_off:
        out.append("take off (AB): %.1f s, %.0f kt, ground roll %.0f m, max pitch %.1f, crashed=%s %s"
                   % (lift_off[0], lift_off[1] * 1.944, lift_off[2], max_pitch, a.crashed, a.why))
    else:
        out.append("take off FAILED: speed %.0f pitch %.1f crashed=%s %s" % (a.speed, a.pitch_deg(), a.crashed, a.why))

    for height in (300, 9000):
        for throttle, label in ((d.m_Engine.m_fAfterburnerDetent, "MIL"), (1.0, "AB")):
            a = airborne(d, height, 220)
            a.throttle = throttle
            a.d.m_Engine.m_fFuelScale = 0
            a.run(300, lambda s: hold(s, clamp((height - s.pos[1]) * 0.05, -20, 20)))
            out.append("level %5d m %-3s: Mach %.2f (%.0f kt true), alt %.0f, alpha %.1f"
                       % (height, label, a.mach, a.speed * 1.944, a.pos[1], a.alpha / D2R))
    d = load(name)

    a = airborne(d, 1000, 250)
    a.throttle = 1
    a.run(1)
    peak = roll_peak = 0
    a.in_pitch = 1
    for _ in range(int(3 / DT)):
        a.step()
        peak = max(peak, a.load)
    out.append("full aft stick at 250 m/s: peak %.1f g, alpha %.1f deg" % (peak, a.alpha / D2R))
    a = airborne(d, 1000, 250)
    a.run(1)
    a.in_roll = 1
    for _ in range(int(1.5 / DT)):
        a.step()
        roll_peak = max(roll_peak, a.p / D2R)
    out.append("full roll: %.0f deg/s" % roll_peak)

    a = airborne(d, 1000, 220)
    a.throttle = 1
    heading = []

    def turn(s):
        s.in_roll = clamp((78 - s.bank_deg()) * 0.03, -1, 1)
        s.in_pitch = clamp(0.6 + (0 - s.vel[1]) * 0.01, 0, 1)
    a.run(10, turn)
    h0 = math.atan2(a.vel[0], a.vel[2])
    a.run(2, turn)
    rate = ((math.atan2(a.vel[0], a.vel[2]) - h0 + math.pi) % (2 * math.pi) - math.pi) / 2 / D2R
    out.append("sustained turn AB: %.1f deg/s at %.0f kt, %.1f g" % (rate, a.speed * 1.944, a.load))

    a = airborne(d, 1000, 200)
    a.run(60, None)
    out.append("hands off 60 s: alt 1000 -> %.0f, pitch %.1f, bank %.1f, speed %.0f" % (a.pos[1], a.pitch_deg(), a.bank_deg(), a.speed))

    a = airborne(d, 2000, 150)
    a.throttle, a.in_pitch = 0, 1
    low = 999
    for _ in range(int(40 / DT)):
        a.step()
        low = min(low, a.speed)
    out.append("idle with full aft stick 40 s: lowest %.0f kt, alpha %.1f, bank %.0f, alt %.0f, crashed=%s"
               % (low * 1.944, a.alpha / D2R, a.bank_deg(), a.pos[1], a.crashed))

    # approach and landing from 100 m: 3 deg glide, flare, brake
    ref = stall_speed(d, 1) * 1.35
    a = airborne(d, 100, ref + 5)
    a.gear, a.gear_down, a.in_flaps, a.flaps = 1, True, 2, 1
    touch = None
    cg = d.m_Mass.m_vCentreOfGravity[1]
    a.throttle = 0.4

    def land(s):
        nonlocal touch
        h = s.pos[1] - cg
        if not s.ground and touch is None:
            want = -4.2 if h > 15 else -1.2
            if s.d.m_Control.m_bLandingGains:
                # the stick orders a pitch rate, not a load: a firmer hand
                s.in_pitch = clamp((want - s.vel[1]) * 0.2 - s.q * 3, -0.6, 1)
            else:
                s.in_pitch = clamp((1 - s.up[1]) / 8 + (want - s.vel[1]) * 0.025, -0.4, 0.6)
            s.throttle = clamp(0.35 + (ref - s.speed) * 0.04, 0, 0.8) if h > 8 else 0
        else:
            if touch is None:
                touch = (s.speed, s.vel[1], s.pos[2])
            s.in_pitch, s.throttle, s.brake, s.in_airbrake = 0, 0, 1, True
    a.run(90, land)
    if touch:
        out.append("landing: touch down %.0f kt, sink %.1f m/s, stopped after %.0f m (speed %.1f), crashed=%s %s"
                   % (touch[0] * 1.944, -touch[1], a.pos[2] - touch[2], a.speed, a.crashed, a.why))
    else:
        out.append("landing: never touched, alt %.0f speed %.0f crashed=%s %s" % (a.pos[1], a.speed, a.crashed, a.why))
    print("\n".join(out))


if __name__ == "__main__":
    for preset in sys.argv[1:] or sorted(p.stem[7:] for p in (ROOT / "Configs/Aircraft").glob("*.conf")):
        trial(preset)
