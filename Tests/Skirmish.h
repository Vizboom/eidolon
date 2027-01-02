// A stand-in for whoever is playing, shared by the tests: fights a pack or a master beside the paladin. Include after <map>, <cmath> and the core.
#pragma once

/** A player with two hands and ordinary eyes. Heed is the share of warnings he acts on: 0 stands in everything and never stops a cast. */
struct Outcome { bool bWon, bHeroFell, bPaladinFell; float Seconds, Health; };
static Outcome Skirmish(unsigned Seed, float Heed, int Pack, int BossAt, const HeroBuild& Build, int Level)
{
	Battle B; B.Random.State = Seed; B.FoeLevel = Level; B.Build = Build; B.Reset(0, 0, 0); if (BossAt >= 0) B.AddBoss(BossAt, 15, 0, 3.14f);
	float MidX = 0, MidY = 0; int Stood = 0;
	for (int i = 0; i < SpotCount(); ++i) if (Spot(i).Pack == Pack) { MidX += Spot(i).X; MidY += Spot(i).Y; ++Stood; }
	for (int i = 0; i < SpotCount(); ++i) if (Spot(i).Pack == Pack) B.AddMob(FindMob(Spot(i).Mob), 15 + Spot(i).X - MidX / static_cast<float>(Stood), Spot(i).Y - MidY / static_cast<float>(Stood), 3.14f, Pack);
	const size_t Pal = static_cast<size_t>(B.AddPaladin(-1, 2.7f, 0)); float DashX = 0, DashY = 0; bool bDash = false;
	Rng Luck; Luck.State = Seed * 31u + 7u; std::map<int, bool> Minded; // by caster: whether he noticed this cast
	B.OnEvent = [&](const Event& E)
	{
		if (E.Type == EEvent::Dash && E.Source != 0) { Fighter& F = B.Units[static_cast<size_t>(E.Source)]; F.X = E.X; F.Y = E.Y; }
		else if (E.Type == EEvent::Dash) { bDash = true; DashX = E.X; DashY = E.Y; }
		if (E.Type == EEvent::CastStart) Minded[E.Source] = Luck.Next() < Heed;
	};
	const float Dt = 1.f / 60; Outcome R{};
	while (B.Time < 240 && B.Units[0].bAlive)
	{
		Fighter& P = B.Units[0]; int Foe = -1; float Best = 1e9f; bool bAny = false;
		for (const Fighter& F : B.Units)
		{
			if (F.bAlly || !F.bAlive) continue;
			bAny = true;
			float D = std::hypot(F.X - P.X, F.Y - P.Y) - (F.Id == P.Target ? 3.f : 0.f);
			if (Heed > 0) { if (F.Kit[0] && F.Kit[0]->Kind() == EShape::Mend) D -= 20; else if (F.Reach > 0) D -= 8; if (F.Cast && F.Cast->Interruptible() && Minded[F.Id] && P.Cooldown[static_cast<int>(EAbility::Pummel)] <= 0) D -= 12; }
			if (D < Best) { Best = D; Foe = F.Id; }
		}
		if (!bAny) { R.bWon = true; break; }
		const Fighter& W = B.Units[static_cast<size_t>(Foe)];
		B.Select(Foe);
		for (int i = 0; i < static_cast<int>(EAbility::BarCount); ++i)
		{
			const EAbility Id = static_cast<EAbility>(i);
			if (Id == EAbility::Pummel && !(W.Cast && W.Cast->Interruptible() && Minded[Foe] && W.CastT > 0.45f)) continue; // kept for when it is needed
			if (Id == EAbility::LastStand && P.Health > P.Stats.Health * 0.4f) continue;
			B.Use(Id);
		}
		if (bDash) { P.X = DashX; P.Y = DashY; bDash = false; }
		const float A = std::atan2(W.Y - P.Y, W.X - P.X), D = std::hypot(W.X - P.X, W.Y - P.Y); float VX = 0, VY = 0;
		const Fighter* Threat = nullptr; bool bWaiting = false;
		for (const Fighter& F : B.Units) if (!F.bAlly && F.bAlive && F.Cast && Minded[F.Id] && F.CastT > 0.45f) { if (Battle::InDanger(F, P.X, P.Y)) Threat = &F; else if (Battle::InDanger(F, P.X + std::cos(A) * 1.5f, P.Y + std::sin(A) * 1.5f)) bWaiting = true; }
		if (Threat)
		{
			float Out = Threat->CastDir + (WrapAngle(std::atan2(P.Y - Threat->Y, P.X - Threat->X) - Threat->CastDir) < 0 ? -1.57f : 1.57f);
			if (Threat->Cast->Kind() != EShape::Cone) { const bool bSpot = Threat->Cast->Kind() == EShape::Spot; const float CX = bSpot ? Threat->SpotX : Threat->X, CY = bSpot ? Threat->SpotY : Threat->Y; Out = std::hypot(P.X - CX, P.Y - CY) > 0.2f ? std::atan2(P.Y - CY, P.X - CX) : A + 3.14f; }
			VX = std::cos(Out); VY = std::sin(Out);
		}
		else if (D > 2.2f + W.Stats.Radius && !bWaiting) { VX = std::cos(A); VY = std::sin(A); }
		if (P.StunT <= 0) { P.X += VX * P.Stats.Speed * Dt; P.Y += VY * P.Stats.Speed * Dt; } P.Dir = A;
		for (Fighter& F : B.Units) if (!F.bPlayer) { F.X += F.WantX * F.Stats.Speed * Dt; F.Y += F.WantY * F.Stats.Speed * Dt; }
		B.Step(Dt);
	}
	R.Seconds = B.Time; R.Health = B.Units[0].Health / B.Units[0].Stats.Health; R.bHeroFell = !B.Units[0].bAlive; R.bPaladinFell = !B.Units[Pal].bAlive;
	return R;
}
