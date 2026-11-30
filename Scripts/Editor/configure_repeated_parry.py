"""Connect the existing Stellar Guard In and Parry rows in the local project."""

import os

import unreal as u


def prop(obj, name):
    return obj.get_editor_property(name)


def add_filter(row, field, rule_type, participant):
    rules = list(prop(row, field))
    expected = participant.export_text()
    if any(expected == entry.export_text() for rule in rules for entry in prop(rule, "participant_filters")):
        return False
    rule = rule_type()
    rule.set_editor_property("participant_filters", [participant])
    row.set_editor_property(field, [*rules, rule])
    return True


pawn_path = os.environ.get("STELLAR_PARRY_PAWN", "/Game/01_Character/01_Player/BP_CPlayer_Stellar")
verify_only = os.environ.get("STELLAR_PARRY_VERIFY", "0") == "1"
assert pawn_path in (
    "/Game/01_Character/01_Player/BP_CPlayer_Stellar",
    "/Game/01_Character/01_Player/Stellar/BP_CPlayer_Stellar",
), pawn_path
blueprint = u.EditorAssetLibrary.load_asset(pawn_path)
assert blueprint and blueprint.get_path_name().split(".")[0] == pawn_path
pawn = u.get_default_object(blueprint.generated_class())
actions = pawn.get_component_by_class(u.CActionComponent)
reactions = pawn.get_component_by_class(u.CReactionComponent)
action_rows = list(prop(actions, "action_datas"))
reaction_rows = list(prop(reactions, "reaction_datas"))
guard, = [row for row in action_rows if prop(prop(row, "action_data_key"), "action_type") == u.ActionType.GUARD
          and prop(prop(row, "action_data_key"), "action_index") == 1]
parries = [row for row in reaction_rows if prop(prop(row, "reaction_data_key"), "reaction_type") == u.ReactionType.PARRY]
assert parries, pawn_path

want = u.ExecutionInterventionParticipantFilter()
want.set_editor_properties(dict(domain=u.ExecutionDomain.REACTION, reaction_type=u.ReactionType.PARRY))
allow = u.ExecutionInterventionParticipantFilter()
allow.set_editor_properties(dict(domain=u.ExecutionDomain.ACTION, action_type=u.ActionType.GUARD, index=1))
changes = [add_filter(guard, "want_intervention_rules", u.ExecutionInterventionWantRule, want)]
changes.extend(add_filter(row, "allow_intervention_rules", u.ExecutionInterventionAllowRule, allow) for row in parries)

if verify_only:
    assert not any(changes), "Stored Guard In or Parry rules are missing"
elif any(changes):
    actions.set_editor_property("action_datas", action_rows)
    reactions.set_editor_property("reaction_datas", reaction_rows)
    u.BlueprintEditorLibrary.compile_blueprint(blueprint)
    assert u.EditorAssetLibrary.save_loaded_asset(blueprint, False), pawn_path

u.log(f"W09 P07 {pawn_path}: Guard In and {len(parries)} Parry row(s) connected. VerifyOnly={verify_only}.")
