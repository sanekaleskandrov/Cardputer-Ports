"""Reproduce throttle oversteer on a fixed piece of Drift Park asphalt."""
import os,subprocess
from pathlib import Path
tmp=Path(os.environ['TEMP'])/'opencode'
work=tmp/'frl-build'
source=Path(__file__).with_name('game.c').read_text('utf8')
source=source.replace('#include "test.h"',r'''
int main(void){
    initGame();page=RACE;
    for(model=0;model<24;model++){
        assert(loadCar());prepareScene();assert(loaded);
        for(int i=0;i<7;i++){
            if(model&&i!=1)continue;
            reset();car.speed=i==0?10:i==2?23:16;
            if(i==4)assist=0;
            printf("%02d v%.0f %s",model,car.speed,i==3?"lift":i==4?"manual":i==5?"switch":i==6?"hold":"gas");
            for(int j=0;j<(i==6?100:60);j++){
                // Reset only world coordinates so walls and grass don't affect the curve.
                car.x=34;car.z=-40;
                update(j<30||i==6?LEFT|(i==3?0:GAS):i==5?GAS|RIGHT:0,0,.05f);
                if(j%5==4)printf(" %5.2f", -car.slide);
                if(j==29)printf(" [v%.1f, DP%.1f] ",car.speed,car.score);
            }
            puts("");assist=1;
        }
    }
}
''')
(work/'drift_test.c').write_text(source,encoding='utf8')
subprocess.run([tmp/'cru-zig/ziglang/zig.exe','cc','-DHOST','-O1','drift_test.c','-o','drift_test.exe'],cwd=work,check=True)
subprocess.run([work/'drift_test.exe'],cwd=work,check=True)
