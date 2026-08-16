import angr
import claripy
import sys
def main(argv):
    project = angr.Project(argv[1], load_options={
        'auto_load_libs': False
    })
# The binary is calling read(stdin, flag, sizeof(flag))
    flag = claripy.BVS('flag', 32)
    state = project.factory.entry_state(
        stdin=flag
    )
#    state.add_constraints(flag.get_byte(50) != claripy.BVV(0, 8))
    simulation = project.factory.simgr(state)#, veritesting=True)

    def is_successful(state):
        stdout_output = state.posix.dumps(sys.stdout.fileno())
        return b'''Flag''' in stdout_output

    def should_abort(state):
        stdout_output = state.posix.dumps(sys.stdout.fileno())
        return b'''Not flag''' in stdout_output

    simulation.explore(find=is_successful, avoid=should_abort)
    if simulation.found:
        solution_state = simulation.found[0]
        print(simulation.found)
        print("Solution found ")
        with open("output", "wb+") as f:
            f.write(solution_state.solver.eval(flag, cast_to=bytes))
            print(solution_state.solver.eval(flag, cast_to=bytes))
    else:
        raise Exception('Could not find the solution')

if __name__ == '__main__':
    main(sys.argv)
