import assert from "node:assert/strict";
import {readFileSync,writeFileSync,mkdtempSync,rmSync} from "node:fs";
import {tmpdir} from "node:os";
import {join} from "node:path";
import {spawnSync} from "node:child_process";
import vm from "node:vm";
const out=process.argv[2];
const {atumStore,atumBootloader}=vm.runInThisContext(readFileSync("web/burner.js","utf8")+"\n({atumStore,atumBootloader})");
const wasm=readFileSync(join(out,"burner.wasm")), image=readFileSync(join(out,"kernel.img"));
const mode=process.argv[3];
if(!mode){
    const dir=mkdtempSync(join(tmpdir(),"atum-burner-"));
    try{
        for(const m of ["write","read"]){
            const r=spawnSync(process.execPath,[process.argv[1],out,m,join(dir,"store.json")],{stdio:"inherit"});
            assert.equal(r.status,0);
        }
    }finally{rmSync(dir,{recursive:true,force:true})}
}else{
    const path=process.argv[4];let data={};
    try{data=JSON.parse(readFileSync(path,"utf8"))}catch(e){if(e.code!=="ENOENT")throw e}
    const flush=()=>writeFileSync(path,JSON.stringify(data),{flush:true});
    const storage={getItem:k=>data[k]??null,setItem:(k,v)=>{data[k]=v;flush()},removeItem:k=>{delete data[k];flush()}};
    const store=atumStore(storage,"test"),b=atumBootloader(wasm,store);
    assert.equal(b.capacity(),1048576);
    if(mode==="write"){
        assert.equal(b.rx(),-1);
        for(let i=0;i<256;i++){
            assert.equal(b.tx(i),1);assert.equal(b.tx(i),0);assert.equal(b.rx(),i);assert.equal(b.rx(),-1);
            assert.equal(b.write(i,i),1);assert.equal(b.read(i),i);
        }
        assert.equal(b.write(0,0x13),1);assert.equal(b.write(b.capacity(),0),0);assert.equal(b.read(b.capacity()),-1);
        assert.ok(store.install(256,image));
        for(const i of [0,4,6,8,12,16,20]){
            assert.equal(b.write(256+i,image[i]^255),1);
            assert.equal(b.boot(256),null);
            assert.equal(b.write(256+i,image[i]),1);
        }
        assert.equal(b.boot(256).result,42);
        assert.equal(b.boot(b.capacity()),null);
        console.log("WASM BURNER PASS | all bytes, bounds, header/CRC, independent kernel");
    }else{
        assert.equal(b.read(0),0x13);assert.equal(b.boot(256).result,42);
        console.log("WASM BURNER PASS | persistent file-backed host storage after process restart");
    }
}
