plugins {
   pureKotlinModule
   testFixtures
}

dependencies {
   api(libs.kotlin.coroutines)

   testFixturesApi(projects.bluetooth.api)
   testFixturesApi(projects.bucketsync.api)
   testFixturesApi(libs.pebblekit.api)
}
