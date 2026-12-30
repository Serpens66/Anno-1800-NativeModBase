# Imitates only names and signatures of the game's objects.
import sys, types
class Events:
    def __init__(self): self.lists, self.reads = {}, []
    def __getattr__(self, name):
        if not name.startswith('on'): raise AttributeError(name)
        self.reads.append(name)
        return self.lists.setdefault(name, [])
    def fire(self, name, value):
        for h in list(self.lists.get(name, [])): h(value)
        return len(self.lists.get(name, []))
class Utils:
    log, keys = [], None
    def getReplayScriptName(self): return 'Größe ☃'
    def getReplayOutputFolder(self): return ''
    def getErrorOutput(self): return 'x' * 100001
    def getPauseTime(self): return 1234
    def getAbortReplay(self): return False
    def addToReplayLog(self, text): self.log.append(text)
    def finishReplay(self, ok):
        if type(ok) is not bool: raise TypeError('incompatible function arguments')
    def doSuccessChecks(self, n): pass
    def doTestEnvironmentCheck(self): raise SystemExit(3)
    def fakePressedKeys(self, keys): self.keys = keys
class Any:
    def __getattr__(self, name): return lambda *a: (name,) + a
class Level(int): pass
Anno6 = types.ModuleType('Anno6'); sys.modules['Anno6'] = Anno6
class LogLevel: Error = Level(1)
Anno6.LogLevel = LogLevel; del Anno6
class Vec:
    x = 1.0
    def __str__(self): return 'Vec'
    def add(self, v): return self.x + v
# As in the game: works through fget/fset only, normal access raises TypeError
values = {'sound': 0.0, 'daytime': 13.0}
class pybind11_static_property(property):
    def __get__(self, o, c): return self.fget(c, c)
    def __set__(self, o, v): self.fset(o, v)
def read_sound(game):
    if type(game) is not Game: raise TypeError('incompatible function arguments')
    return values['sound']
class Game(Any): soundEmitterPositionOffset = pybind11_static_property(read_sound, lambda v: values.update(sound=v))
class Session(Any):
    daytime = pybind11_static_property(lambda: values['daytime'], lambda v: values.update(daytime=v))
    @staticmethod
    def daytime2(v): values['daytime'] = v
vec = Vec()
gameevents, utils, game, session, net, console = Events(), Utils(), Game(), Session(), Any(), Any()
