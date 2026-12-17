// Position is the keyboard hover point. A radio starts on the ground or the deck below.
export const spots={
  works:{title:'Sierra Works',tab:'Sierra',place:'Mountain west',info:'Skim the silo yard, thread the turbine hall or dive through the broken roof. Fly as long as you like.',
    view:[[-6,10.5,44],[9,6,-2]],launches:{
      yard:['Silo yard',[0,2.5,32]],hall:['Power hall',[-87,2.5,35]],tower:['Tower gap',[31,2.5,26]],gallery:['Skybridge',[74,16.2,3],Math.PI/2]
    }},
  detroit:{title:'Motor Works',tab:'Detroit',place:'Detroit, USA',info:'Slip between two assembly halls. Follow the columns upstairs and cross the street inside the steel bridge.',
    view:[[12.6,6.1,32],[19.5,9,0]],launches:{
      boulevard:['Boulevard',[18,2.5,42]],bridge:['Bridge deck',[2.4,11.1,0],-Math.PI/2,9],columns:['Colonnade',[-4.8,6.65,46.8],0,4.5]
    }},
  tower:{title:'Sambre Stack',tab:'Charleroi',place:'Charleroi, Belgium',info:'Climb the cooling tower, drop through its open crown and exit between the concrete ribs by the canal.',
    view:[[66,44,117],[-8,33,-4]],launches:{
      canal:['South bank',[-19,3.2,82]],spill:['Spillway',[-19,13,18],0,8.01],turbine:['Turbines',[97,3,62]]
    }},
  hotel:{title:'Mar Azul',tab:'Ibiza',place:'Ibiza, Spain',info:'Explore the abandoned hotel above the cove. Link the atrium dive, open rooms and sunken terraces.',
    view:[[47,15,51],[10,7,-16]],launches:{
      lobby:['Hotel lobby',[18,2.5,43]],stage:['Amphitheater',[-59,2.5,44]],arcade:['East arcade',[92,2.5,45]]
    }},
  packard:{title:'Packard Plant',tab:'Packard',place:'Detroit, USA',info:'Fly under the bridge on East Grand Boulevard. A 2017 USGS lidar survey sets the scale of the surrounding buildings.',
    survey:{title:'U.S. Geological Survey · The National Map, 3DEP lidar point cloud',year:2017,license:'Public domain',
      url:'https://catalog.data.gov/dataset/lidar-point-cloud-usgs-national-map-3dep-downloadable-data-collection'},
    // A slightly lower aim keeps the sign above the animated display quad.
    view:[[-9,5.3,39],[0,6,0]],hangar:[[-5,4,45],[0,-1,0]],launches:{
      grand:['Grand Boulevard',[0,2.5,46]],viaduct:['Viaduct',[0,7.7,0],-Math.PI/2,5.55],press:['Press hall',[31,2.5,-4]]
    }}
}
export function launch(spot,spawn){
  const {launches}=spots[spot]||spots.works
  const [name,point,yaw=0,deck=0]=launches[spawn]||Object.values(launches)[0]
  return {name,point,yaw,deck}
}
