import { defineConfig, type Plugin } from 'vite';
import react from '@vitejs/plugin-react';
import { execFile } from 'node:child_process';
import { promisify } from 'node:util';
import { resolve } from 'node:path';
const run = promisify(execFile);
function arduinoBridge():Plugin {
  const handler = async (req:import('node:http').IncomingMessage,res:import('node:http').ServerResponse,next:()=>void) => {
    const url=req.url||'';
    if(!url.startsWith('/api/arduino/'))return next();
    res.setHeader('Content-Type','application/json');
    const reply=(status:number,data:unknown)=>{res.statusCode=status;res.end(JSON.stringify(data))};
    try{
      const action=url.split('?')[0].slice('/api/arduino/'.length);
      if(action==='boards'&&req.method==='GET'){const {stdout}=await run('arduino-cli',['board','list','--format','json'],{timeout:15000});return reply(200,JSON.parse(stdout))}
      if(req.method!=='POST'||!['compile','upload'].includes(action))return reply(404,{error:'Unknown operation'});
      let raw='';for await(const chunk of req){raw+=chunk;if(raw.length>2048)return reply(413,{error:'Request too large'})}
      const input=JSON.parse(raw) as {board?:string;port?:string};
      if(input.board!=='uno'&&input.board!=='nano')return reply(400,{error:'Unsupported board'});
      const fqbn=input.board==='uno'?'arduino:avr:uno':'arduino:avr:nano';
      const sketch=resolve(process.cwd(),'firmware','MazeLab');
      const args=action==='compile'?['compile','--fqbn',fqbn,sketch]:['upload','-p',input.port||'','--fqbn',fqbn,sketch];
      if(action==='upload'&&!/^COM[1-9][0-9]{0,2}$/i.test(input.port||''))return reply(400,{error:'Use a COM port such as COM3'});
      const {stdout,stderr}=await run('arduino-cli',args,{timeout:120000,maxBuffer:4*1024*1024});
      return reply(200,{output:stdout+stderr});
    }catch(error){const e=error as Error&{stdout?:string;stderr?:string};return reply(500,{error:e.message,output:(e.stdout||'')+(e.stderr||'')})}
  };
  return {name:'mazelab-arduino-local-bridge',configureServer(server){server.middlewares.use(handler)},configurePreviewServer(server){server.middlewares.use(handler)}};
}
export default defineConfig({plugins:[react(),arduinoBridge()],server:{host:'127.0.0.1'},preview:{host:'127.0.0.1'}});
