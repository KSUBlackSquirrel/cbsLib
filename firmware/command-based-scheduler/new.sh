#!/bin/sh
# Creates a subsystem or command from the Command-Based Scheduler templates.
# Run it through make from the project folder (see command-based-scheduler.mk):
#
#     make subsystem NAME=Intake
#     make command NAME=SpinIntake SUBSYSTEM=Intake
#     make command NAME=Rumble
#
# Usage: new.sh <subsystem|command> <name> [subsystem] [autoRegister]

set -e

kind=$1
name=$2
subsystemName=$3
autoRegister=${4:-1}

templates=include/command-based-scheduler/templates
robot=src/robot.cpp

fail() {
    printf 'error: %s\n' "$1" >&2
    exit 1
}

# checkName <name> <variable> - must be a usable C++ class name
checkName() {
    case $1 in
        '') fail "$2 is required, e.g. make $kind NAME=Intake" ;;
        [!A-Za-z]* | *[!A-Za-z0-9_]*) fail "$2=$1 is not a valid name (letters, digits and _, starting with a letter)" ;;
    esac
}

upperFirst() {
    printf '%s%s' "$(printf '%s' "$1" | cut -c1 | tr '[:lower:]' '[:upper:]')" "$(printf '%s' "$1" | cut -c2-)"
}

lowerFirst() {
    printf '%s%s' "$(printf '%s' "$1" | cut -c1 | tr '[:upper:]' '[:lower:]')" "$(printf '%s' "$1" | cut -c2-)"
}

# withSuffix <name> <suffix> - Intake -> IntakeSubsystem, IntakeSubsystem stays as-is
withSuffix() {
    n=$(upperFirst "$1")
    case $n in
        *"$2") printf '%s' "$n" ;;
        *) printf '%s%s' "$n" "$2" ;;
    esac
}

# fromTemplate <template> <output> <sed args...> - copy a template without its
# "how to use this template" doc comment, applying the edits
fromTemplate() {
    template=$1
    output=$2
    shift 2
    [ ! -e "$output" ] || fail "$output already exists"
    mkdir -p "$(dirname "$output")"
    sed -e '/^\/\*\*/,/^ \*\//d' "$@" "$templates/$template" > "$output"
    printf 'Created %s\n' "$output"
}

# insertBefore <marker> <line> - add line to robot.cpp above the marker comment,
# keeping the file's line endings
insertBefore() {
    if ! grep -q -- "$1" "$robot"; then
        printf '  No "%s" marker in %s - add this line yourself:\n    %s\n' "$1" "$robot" "$2"
        return
    fi
    cr=$(printf '\r')
    while IFS= read -r l || [ -n "$l" ]; do
        case $l in
            *"$1"*)
                case $l in
                    *"$cr") printf '%s\r\n' "$2" ;;
                    *) printf '%s\n' "$2" ;;
                esac ;;
        esac
        printf '%s\n' "$l"
    done < "$robot" > "$robot.tmp"
    mv "$robot.tmp" "$robot"
}

# register <include line> <declaration> <declaration marker>
register() {
    if [ ! -f "$robot" ]; then
        printf 'Add where you declare your subsystems and commands (e.g. src/main.cpp):\n    %s\n    %s\n' "$1" "$2"
        return
    fi
    if [ "$autoRegister" != 1 ]; then
        printf 'Add to %s:\n    %s\n    %s\n' "$robot" "$1" "$2"
        return
    fi
    insertBefore "cbs:includes" "$1"
    insertBefore "$3" "$2"
    printf 'Added to %s:\n    %s\n    %s\n' "$robot" "$1" "$2"
}

case $kind in
    subsystem)
        checkName "$name" NAME
        class=$(withSuffix "$name" Subsystem)
        [ "$class" != Subsystem ] || fail "NAME needs more than just \"Subsystem\""
        file=$(lowerFirst "$class").h
        var=$(lowerFirst "${class%Subsystem}")Sub

        fromTemplate template_subsystem.h "include/subsystems/$file" \
            -e "s/TemplateSubsystem/$class/g"
        register "#include \"subsystems/$file\"" "$class $var;" "cbs:subsystems"
        ;;

    command)
        checkName "$name" NAME
        class=$(withSuffix "$name" Command)
        [ "$class" != Command ] || fail "NAME needs more than just \"Command\""
        file=$(lowerFirst "$class").h
        var=$(lowerFirst "${class%Command}")Cmd

        if [ -n "$subsystemName" ]; then
            checkName "$subsystemName" SUBSYSTEM
            subsystemClass=$(withSuffix "$subsystemName" Subsystem)
            subsystemFile=$(lowerFirst "$subsystemClass").h
            subsystemVar=$(lowerFirst "${subsystemClass%Subsystem}")Sub
            [ -e "include/subsystems/$subsystemFile" ] ||
                fail "include/subsystems/$subsystemFile not found - create it first: make subsystem NAME=$subsystemName"

            fromTemplate template_command.h "include/commands/$file" \
                -e "s#command-based-scheduler/templates/template_subsystem.h#subsystems/$subsystemFile#" \
                -e "s/TemplateCommand/$class/g" \
                -e "s/TemplateSubsystem/$subsystemClass/g"
            declaration="$class $var{&$subsystemVar};"
        else
            # No subsystem: drop the include, constructor argument, requirement and member
            fromTemplate template_command.h "include/commands/$file" \
                -e '/template_subsystem\.h/d' \
                -e 's#^  // Store the subsystem.*#  // Add constructor arguments for anything the command needs.#' \
                -e '/can control it at the same time\./d' \
                -e 's/explicit TemplateCommand(TemplateSubsystem\* subsystem) : m_subsystem(subsystem) {/TemplateCommand() {}/' \
                -e '/addRequirements(m_subsystem);/,/^  }$/d' \
                -e 's#^  TemplateSubsystem\* m_subsystem;#  // Declare state the command needs here, e.g. pros::Timer m_timer;#' \
                -e "s/TemplateCommand/$class/g"
            declaration="$class $var;"
        fi
        register "#include \"commands/$file\"" "$declaration" "cbs:commands"
        printf 'Bind it in configureBindings(), e.g.:\n    controller.A().onTrue(&%s);\n' "$var"
        ;;

    *)
        fail "unknown kind \"$kind\" - use: make subsystem NAME=... or make command NAME=..."
        ;;
esac
